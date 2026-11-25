#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <DHT.h>
#include <SD.h>
#include <SPI.h>
#include <WebServer.h>
#include <WiFi.h>
#include <Wire.h>
#include <ctype.h>
#include <esp_timer.h>
#include <math.h>

#include "Clock.h"
#include "Config.h"
#include "DashboardPage.h"
#include "Monitor.h"
#include "Pms5003.h"

namespace {
constexpr char CSV_PATH[] = "/historico.csv";
constexpr char CSV_HEADER[] =
    "hora,tempo_ligado_s,pm1_ug_m3,pm25_ug_m3,pm10_ug_m3,temperatura_c,umidade_pct,faixa\r\n";
constexpr uint32_t WIFI_CHECK_MS = 1000;
constexpr uint32_t AP_RETRY_MS = 15000;
constexpr uint32_t DEBOUNCE_MS = 45;
constexpr uint32_t BUZZER_PULSE_MS = 180;
constexpr uint32_t BUZZER_PERIOD_MS = 1500;

enum class Faixa { Indisponivel, Baixa, Atencao, Alta };

struct Amostra {
  uint32_t sequencia = 0;
  char hora[20] = {};
  EstadoPms pms = EstadoPms::Aquecendo;
  Particulas pm;
  Faixa faixa = Faixa::Indisponivel;
  float temperatura = NAN;
  float umidade = NAN;
};

Adafruit_ILI9341 tft(&SPI, Config::TFT_DC, Config::TFT_CS, Config::TFT_RST);
DHT am2302(Config::AM2302_DATA, DHT22);
HardwareSerial pmsSerial(2);
Pms5003 pms;
WebServer server(80);

Amostra amostra;
bool sdReady = false;
bool silenciado = false;
bool buttonInput = HIGH;
bool buttonStable = HIGH;
bool buzzerEnabled = false;
bool buzzerOutput = false;
uint32_t buttonChangedAt = 0;
uint32_t buzzerCycleAt = 0;
uint32_t lastSampleAt = 0;
uint32_t lastLogAt = 0;
uint32_t lastNetworkCheck = 0;
uint32_t lastApAttempt = 0;
IPAddress apAddress;
IPAddress stationAddress;
bool apStarted = false;

const char* faixaName(Faixa faixa) {
  switch (faixa) {
    case Faixa::Baixa: return "baixa";
    case Faixa::Atencao: return "atencao";
    case Faixa::Alta: return "alta";
    default: return "indisponivel";
  }
}

const char* pmsName(EstadoPms estado) {
  switch (estado) {
    case EstadoPms::Ok: return "ok";
    case EstadoPms::Aquecendo: return "aquecendo";
    default: return "sem_dados";
  }
}

Faixa classify(uint16_t pm25) {
  if (pm25 >= Config::LIMIAR_ALTA) {
    return Faixa::Alta;
  }
  return pm25 >= Config::LIMIAR_ATENCAO ? Faixa::Atencao : Faixa::Baixa;
}

const char* booleanJson(bool value) {
  return value ? "true" : "false";
}

void formatPm(char* dest, size_t length, uint16_t value, const char* unavailable) {
  if (amostra.pms == EstadoPms::Ok) {
    snprintf(dest, length, "%u", static_cast<unsigned>(value));
  } else {
    snprintf(dest, length, "%s", unavailable);
  }
}

void formatFloat(char* dest, size_t length, float value, const char* unavailable) {
  if (isfinite(value)) {
    snprintf(dest, length, "%.1f", static_cast<double>(value));
  } else {
    snprintf(dest, length, "%s", unavailable);
  }
}

void readClock(char (&date)[20]) {
  date[0] = '\0';
  if (const auto now = Clock::read()) {
    memcpy(date, "YYYY-MM-DDThh:mm:ss", sizeof(date));
    now->toString(date);
  }
}

void setClock(const char* command) {
  constexpr char pattern[] = "RTC ####-##-## ##:##:##";
  bool matches = strlen(command) == sizeof(pattern) - 1;
  for (size_t i = 0; matches && i < sizeof(pattern) - 1; ++i) {
    matches = pattern[i] == '#'
        ? isdigit(static_cast<unsigned char>(command[i]))
        : command[i] == pattern[i];
  }
  if (!matches) {
    Serial.println("Use RTC AAAA-MM-DD HH:MM:SS");
    return;
  }

  unsigned year, month, day, hours, minutes, seconds;
  sscanf(command, "RTC %4u-%2u-%2u %2u:%2u:%2u",
         &year, &month, &day, &hours, &minutes, &seconds);
  if (year < 2000 || year > 2099 || month < 1 || month > 12 ||
      day < 1 || day > 31 || hours > 23 || minutes > 59 || seconds > 59) {
    Serial.println("Data ou hora invalida. Use um ano entre 2000 e 2099.");
    return;
  }
  const DateTime requested(year, month, day, hours, minutes, seconds);
  if (!requested.isValid()) {
    Serial.println("Data invalida para o mes informado.");
    return;
  }
  if (!Clock::adjust(requested)) {
    Serial.println("Falha ao ajustar DS3231. Confira a ligacao I2C.");
    return;
  }
  const auto confirmed = Clock::read();
  if (!confirmed) {
    Serial.println("Falha ao confirmar o ajuste do DS3231.");
    return;
  }
  const int64_t drift = static_cast<int64_t>(confirmed->unixtime()) - requested.unixtime();
  if (drift < 0 || drift > 2) {
    Serial.println("Falha ao confirmar o ajuste do DS3231.");
    return;
  }

  char date[20] = "YYYY-MM-DDThh:mm:ss";
  Serial.printf("RTC ajustado para %s (horario local).\n", confirmed->toString(date));
}

void readSerialCommand() {
  static char line[32];
  static size_t length = 0;
  static bool overflow = false;

  for (int remaining = 128; remaining > 0 && Serial.available(); --remaining) {
    const char byte = Serial.read();
    if (byte == '\n' || byte == '\r') {
      if (overflow) {
        Serial.println("Use RTC AAAA-MM-DD HH:MM:SS");
      } else if (length != 0) {
        line[length] = '\0';
        setClock(line);
      }
      overflow = false;
      length = 0;
    } else if (length < sizeof(line) - 1) {
      line[length++] = byte;
    } else {
      overflow = true;
    }
  }
}

void readParticles(uint32_t now) {
  while (pmsSerial.available()) {
    const int byte = pmsSerial.read();
    if (byte < 0) {
      break;
    }
    pms.accept(static_cast<uint8_t>(byte), now);
  }
}

void publishSample(uint32_t now) {
  amostra.sequencia++;
  amostra.pms = pms.state(now);
  amostra.pm = pms.reading();
  amostra.faixa = amostra.pms == EstadoPms::Ok ? classify(amostra.pm.pm25) : Faixa::Indisponivel;
  amostra.temperatura = am2302.readTemperature();
  amostra.umidade = am2302.readHumidity();
  readClock(amostra.hora);

  digitalWrite(Config::LED_VERDE, amostra.faixa == Faixa::Baixa);
  digitalWrite(Config::LED_AMARELO, amostra.faixa == Faixa::Atencao);
  digitalWrite(Config::LED_VERMELHO, amostra.faixa == Faixa::Alta);

  char pm25[8];
  formatPm(pm25, sizeof(pm25), amostra.pm.pm25, "--");
  Serial.printf("Amostra %lu | PMS: %s | PM2.5: %s ug/m3 | faixa: %s\n",
                static_cast<unsigned long>(amostra.sequencia), pmsName(amostra.pms),
                pm25, faixaName(amostra.faixa));
}

void mountCard() {
  sdReady = SD.begin(Config::SD_CS, SPI, Config::SD_SPI_HZ);
  if (sdReady) {
    Serial.println("Cartao microSD montado.");
  }
}

void appendHistory() {
  if (!sdReady) {
    mountCard();
    if (!sdReady) {
      return;
    }
  }

  char pm1[8], pm25[8], pm10[8], temperatura[12], umidade[12];
  formatPm(pm1, sizeof(pm1), amostra.pm.pm1, "");
  formatPm(pm25, sizeof(pm25), amostra.pm.pm25, "");
  formatPm(pm10, sizeof(pm10), amostra.pm.pm10, "");
  formatFloat(temperatura, sizeof(temperatura), amostra.temperatura, "");
  formatFloat(umidade, sizeof(umidade), amostra.umidade, "");

  char row[128];
  const auto uptime = static_cast<unsigned long long>(esp_timer_get_time() / 1000000);
  const int size = snprintf(row, sizeof(row), "%s,%llu,%s,%s,%s,%s,%s,%s\r\n",
                            amostra.hora, uptime, pm1, pm25, pm10, temperatura, umidade,
                            faixaName(amostra.faixa));

  File file = SD.open(CSV_PATH, FILE_APPEND);
  bool success = false;
  if (file) {
    const bool headerOk = file.size() != 0 || file.print(CSV_HEADER) == sizeof(CSV_HEADER) - 1;
    success = headerOk && size > 0 && size < static_cast<int>(sizeof(row)) &&
              file.print(row) == static_cast<size_t>(size);
    file.flush();
    file.close();
  }
  if (!success) {
    SD.end();
    sdReady = false;
    Serial.println("Falha ao gravar historico.csv no microSD.");
  }
}

bool updateButton(uint32_t now) {
  const bool input = digitalRead(Config::BOTAO);
  if (input != buttonInput) {
    buttonInput = input;
    buttonChangedAt = now;
  }
  if (buttonStable != buttonInput && now - buttonChangedAt >= DEBOUNCE_MS) {
    buttonStable = buttonInput;
    if (buttonStable == LOW) {
      silenciado = !silenciado;
      return true;
    }
  }
  return false;
}

void updateBuzzer(uint32_t now) {
  const bool enabled = amostra.faixa == Faixa::Alta && !silenciado;
  if (enabled && (!buzzerEnabled || now - buzzerCycleAt >= BUZZER_PERIOD_MS)) {
    buzzerCycleAt = now;
  }
  const bool output = enabled && now - buzzerCycleAt < BUZZER_PULSE_MS;
  if (output != buzzerOutput) {
    digitalWrite(Config::BUZZER, output);
    buzzerOutput = output;
  }
  buzzerEnabled = enabled;
}

constexpr uint16_t TFT_BG = 0x08a3;
constexpr uint16_t TFT_SURFACE = 0x1145;
constexpr uint16_t TFT_TEXT = 0xf79f;
constexpr uint16_t TFT_MUTED = 0xad55;
constexpr uint16_t TFT_GREEN = 0x6f96;
constexpr uint16_t TFT_AMBER = 0xfde9;
constexpr uint16_t TFT_RED = 0xfbae;

void printTft(int x, int y, uint8_t size, uint16_t color, const char* text) {
  tft.setCursor(x, y);
  tft.setTextSize(size);
  tft.setTextColor(color);
  tft.print(text);
}

void drawCell(int x, int width, const char* label, const char* value) {
  tft.fillRoundRect(x, 118, width, 50, 5, TFT_SURFACE);
  printTft(x + 8, 126, 1, TFT_MUTED, label);
  printTft(x + 8, 144, 2, TFT_TEXT, value);
}

void drawDisplay() {
  if (!Config::TFT_ENABLED) {
    return;
  }

  const char* status = amostra.pms == EstadoPms::Aquecendo ? "AQUECENDO PMS" : "SEM DADOS PMS";
  uint16_t statusColor = TFT_MUTED;
  switch (amostra.faixa) {
    case Faixa::Baixa: status = "BAIXA"; statusColor = TFT_GREEN; break;
    case Faixa::Atencao: status = "ATENCAO"; statusColor = TFT_AMBER; break;
    case Faixa::Alta: status = "ALTA"; statusColor = TFT_RED; break;
    default: break;
  }

  char pm1[8], pm25[8], pm10[8], temperatura[12], umidade[12];
  formatPm(pm1, sizeof(pm1), amostra.pm.pm1, "--");
  formatPm(pm25, sizeof(pm25), amostra.pm.pm25, "--");
  formatPm(pm10, sizeof(pm10), amostra.pm.pm10, "--");
  formatFloat(temperatura, sizeof(temperatura), amostra.temperatura, "--");
  formatFloat(umidade, sizeof(umidade), amostra.umidade, "--");

  tft.fillRoundRect(10, 40, 300, 70, 6, TFT_SURFACE);
  printTft(20, 48, 1, TFT_MUTED, "PM2.5 (ug/m3)");
  printTft(20, 65, 4, TFT_TEXT, pm25);
  printTft(154, 72, 2, statusColor, status);

  drawCell(10, 69, "PM1 ug/m3", pm1);
  drawCell(84, 72, "PM10 ug/m3", pm10);
  drawCell(161, 72, "TEMP. (C)", temperatura);
  drawCell(238, 72, "UMID. (%)", umidade);

  tft.fillRect(10, 177, 300, 61, TFT_BG);
  char line[45];
  snprintf(line, sizeof(line), "RTC %s  |  SD %s  |  SOM %s",
           amostra.hora[0] ? "OK" : "--", sdReady ? "OK" : "--",
           silenciado ? "MUDO" : "LIGADO");
  printTft(10, 181, 1, TFT_MUTED, line);
  printTft(10, 195, 1, TFT_TEXT, amostra.hora[0] ? amostra.hora : "RTC sem hora");
  if (apAddress != IPAddress()) {
    snprintf(line, sizeof(line), "Rede do ESP: http://%s", apAddress.toString().c_str());
    printTft(10, 210, 1, TFT_TEXT, line);
  }
  if (stationAddress != IPAddress()) {
    snprintf(line, sizeof(line), "Wi-Fi local: http://%s", stationAddress.toString().c_str());
    printTft(10, 224, 1, TFT_TEXT, line);
  }
}

void respondWithReading() {
  char pm1[8], pm25[8], pm10[8], temperatura[12], umidade[12];
  formatPm(pm1, sizeof(pm1), amostra.pm.pm1, "null");
  formatPm(pm25, sizeof(pm25), amostra.pm.pm25, "null");
  formatPm(pm10, sizeof(pm10), amostra.pm.pm10, "null");
  formatFloat(temperatura, sizeof(temperatura), amostra.temperatura, "null");
  formatFloat(umidade, sizeof(umidade), amostra.umidade, "null");
  char timestamp[24] = "null";
  if (amostra.hora[0]) {
    snprintf(timestamp, sizeof(timestamp), "\"%s\"", amostra.hora);
  }

  char json[324];
  snprintf(json, sizeof(json),
           "{\"sequencia\":%lu,\"hora\":%s,\"pm1\":%s,\"pm25\":%s,\"pm10\":%s,"
           "\"temperatura\":%s,\"umidade\":%s,\"faixa\":\"%s\",\"pms\":\"%s\","
           "\"rtc\":%s,\"sd\":%s,\"silenciado\":%s}",
           static_cast<unsigned long>(amostra.sequencia), timestamp, pm1, pm25, pm10,
           temperatura, umidade, faixaName(amostra.faixa), pmsName(amostra.pms),
           booleanJson(amostra.hora[0] != '\0'), booleanJson(sdReady), booleanJson(silenciado));

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

void respondWithHistory() {
  server.sendHeader("Cache-Control", "no-store");
  if (!sdReady) {
    server.send(503, "text/plain; charset=utf-8", "Cartão microSD indisponível.\n");
    return;
  }
  File file = SD.open(CSV_PATH, FILE_READ);
  if (!file) {
    server.send(404, "text/plain; charset=utf-8", "Histórico ainda vazio.\n");
    return;
  }
  server.sendHeader("Content-Disposition", "attachment; filename=historico.csv");
  server.streamFile(file, "text/csv; charset=utf-8");
  file.close();
}

void configureServer() {
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-cache");
    server.sendHeader("Content-Encoding", "gzip");
    server.send_P(200, PSTR("text/html; charset=utf-8"),
                  reinterpret_cast<PGM_P>(DASHBOARD_GZIP), DASHBOARD_GZIP_SIZE);
  });
  server.on("/api/leitura", HTTP_GET, respondWithReading);
  server.on("/historico.csv", HTTP_GET, respondWithHistory);
  server.onNotFound([]() {
    server.send(404, "text/plain; charset=utf-8", "Página não encontrada.\n");
  });
  server.begin();
}

void startAp(uint32_t now) {
  lastApAttempt = now;
  const IPAddress address(192, 168, 4, 1);
  const IPAddress mask(255, 255, 255, 0);
  apStarted = WiFi.softAPConfig(address, address, mask) &&
              WiFi.softAP(Config::WIFI_AP_SSID, Config::WIFI_AP_PASSWORD);
  if (apStarted) {
    apAddress = WiFi.softAPIP();
    Serial.printf("Rede %s: http://%s\n", Config::WIFI_AP_SSID, apAddress.toString().c_str());
  } else {
    Serial.println("Falha ao iniciar rede do ESP32. Nova tentativa em 15 s.");
  }
}

bool updateNetwork(uint32_t now) {
  if (now - lastNetworkCheck < WIFI_CHECK_MS) {
    return false;
  }
  lastNetworkCheck = now;
  if (!apStarted && now - lastApAttempt >= AP_RETRY_MS) {
    startAp(now);
  }

  const IPAddress address = WiFi.status() == WL_CONNECTED ? WiFi.localIP() : IPAddress();
  if (address != stationAddress) {
    stationAddress = address;
    if (stationAddress != IPAddress()) {
      Serial.printf("Wi-Fi local: http://%s\n", stationAddress.toString().c_str());
    } else {
      Serial.println("Wi-Fi local desconectado. A rede do ESP32 segue disponível.");
    }
    return true;
  }
  return false;
}
} // namespace

void Monitor::begin() {
  Serial.begin(115200);
  Serial.println("\nMonitor de poeira e qualidade do ar");
  Serial.println("Para ajustar o RTC, use RTC AAAA-MM-DD HH:MM:SS");

  pinMode(Config::LED_VERDE, OUTPUT);
  pinMode(Config::LED_AMARELO, OUTPUT);
  pinMode(Config::LED_VERMELHO, OUTPUT);
  pinMode(Config::BUZZER, OUTPUT);
  pinMode(Config::BOTAO, INPUT);
  digitalWrite(Config::BUZZER, LOW);
  buttonInput = digitalRead(Config::BOTAO);
  buttonStable = buttonInput;

  // Ambos os dispositivos SPI começam desmarcados e usam CS independentes.
  pinMode(Config::SD_CS, OUTPUT);
  pinMode(Config::TFT_CS, OUTPUT);
  digitalWrite(Config::SD_CS, HIGH);
  digitalWrite(Config::TFT_CS, HIGH);
  SPI.begin(Config::SPI_SCK, Config::SPI_MISO, Config::SPI_MOSI, -1);
  if (Config::TFT_ENABLED) {
    tft.begin(Config::TFT_SPI_HZ);
    tft.setRotation(1);
    tft.setTextWrap(false);
    tft.fillScreen(TFT_BG);
    printTft(10, 13, 2, TFT_TEXT, "Monitor de ar");
  }

  Wire.begin(Config::I2C_SDA, Config::I2C_SCL);
  Wire.setTimeOut(25);
  am2302.begin();
  pmsSerial.setRxBufferSize(1024);
  pmsSerial.begin(9600, SERIAL_8N1, Config::PMS_RX, -1);
  pms.begin(millis());

  mountCard();
  if (!sdReady) {
    Serial.println("Cartao microSD indisponivel. O monitoramento continua.");
  }

  const bool useStation = Config::WIFI_STA_SSID[0] != '\0';
  WiFi.persistent(false);
  WiFi.mode(useStation ? WIFI_AP_STA : WIFI_AP);
  startAp(millis());
  if (useStation) {
    WiFi.setAutoReconnect(true);
    WiFi.begin(Config::WIFI_STA_SSID, Config::WIFI_STA_PASSWORD);
  }
  configureServer();

  const uint32_t now = millis();
  lastSampleAt = now;
  lastLogAt = now;
  readParticles(now);
  publishSample(now);
  drawDisplay();
}

void Monitor::update() {
  const uint32_t now = millis();
  readSerialCommand();
  readParticles(now);

  const bool buttonChanged = updateButton(now);
  const bool networkChanged = updateNetwork(now);
  const bool sampleDue = now - lastSampleAt >= Config::AMOSTRA_MS;
  const bool logDue = now - lastLogAt >= Config::REGISTRO_MS;
  if (sampleDue) {
    lastSampleAt = now;
    publishSample(now);
  }
  if (logDue) {
    lastLogAt = now;
    appendHistory();
  }
  updateBuzzer(millis());

  if (sampleDue || logDue || buttonChanged || networkChanged) {
    drawDisplay();
  }
  server.handleClient();
  delay(1);
}
