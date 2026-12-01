#include <Arduino.h>
#include <Arduino_LED_Matrix.h>

#include "Climate.h"
#include "Config.h"
#include "Monitor.h"
#include "Panel.h"

namespace {
enum class Faixa { Indisponivel, Dentro, Fora };

ArduinoLEDMatrix matrix;
Climate::Sample amostra;
Faixa faixa = Faixa::Indisponivel;
uint32_t sequencia = 0;
uint32_t lastSampleAt = 0;

// Fonte de 3 por 5 LEDs para números, porcentagem, traço e C de Celsius.
constexpr uint8_t GLYPHS[][5] = {
  {0b111, 0b101, 0b101, 0b101, 0b111},
  {0b010, 0b110, 0b010, 0b010, 0b111},
  {0b111, 0b001, 0b111, 0b100, 0b111},
  {0b111, 0b001, 0b111, 0b001, 0b111},
  {0b101, 0b101, 0b111, 0b001, 0b001},
  {0b111, 0b100, 0b111, 0b001, 0b111},
  {0b111, 0b100, 0b111, 0b101, 0b111},
  {0b111, 0b001, 0b010, 0b010, 0b010},
  {0b111, 0b101, 0b111, 0b101, 0b111},
  {0b111, 0b101, 0b111, 0b001, 0b111},
  {0b100, 0b001, 0b010, 0b100, 0b001},
  {0b000, 0b000, 0b111, 0b000, 0b000},
  {0b111, 0b100, 0b100, 0b100, 0b111},
};

void showMeasurement(float value, bool humidity) {
  constexpr uint8_t PERCENT = 10;
  constexpr uint8_t DASH = 11;
  constexpr uint8_t CELSIUS = 12;
  uint8_t glyphs[3] = {DASH, DASH};
  int length = 2;
  if (isfinite(value)) {
    const int rounded = lroundf(value);
    const int magnitude = rounded < 0 ? -rounded : rounded;
    length = 0;
    if (rounded < 0) {
      glyphs[length++] = DASH;
    }
    if (magnitude >= 100) {
      glyphs[length++] = magnitude / 100;
    }
    if (magnitude >= 10) {
      glyphs[length++] = (magnitude / 10) % 10;
    }
    glyphs[length++] = magnitude % 10;
    if (length < 3) {
      glyphs[length++] = humidity ? PERCENT : CELSIUS;
    }
  }

  uint8_t frame[8][12] = {};
  const int left = (12 - (length * 4 - 1)) / 2;
  for (int letter = 0; letter < length; ++letter) {
    for (int row = 0; row < 5; ++row) {
      for (int col = 0; col < 3; ++col) {
        frame[1 + row][left + letter * 4 + col] = (GLYPHS[glyphs[letter]][row] >> (2 - col)) & 1;
      }
    }
  }
  matrix.renderBitmap(frame, 8, 12);
}

Faixa classify(float temperature) {
  if (!isfinite(temperature)) {
    return Faixa::Indisponivel;
  }
  const int tenths = lroundf(temperature * 10.0f);
  return tenths >= Config::TEMPERATURA_MIN_DECIMOS && tenths <= Config::TEMPERATURA_MAX_DECIMOS
      ? Faixa::Dentro
      : Faixa::Fora;
}

void readClimate() {
  const auto next = Climate::read();
  if (next.sensor == Climate::Sensor::None && (sequencia == 0 || amostra.sensor != Climate::Sensor::None)) {
    Serial.println("Sensor 280 indisponivel. Confira SDA/A4, SCL/A5 e a alimentacao.");
  }
  amostra = next;
  ++sequencia;

  faixa = classify(amostra.temperature);
  digitalWrite(Config::LED_VERDE, faixa == Faixa::Dentro ? HIGH : LOW);
  digitalWrite(Config::LED_VERMELHO, faixa == Faixa::Fora ? HIGH : LOW);
  if (amostra.sensor == Climate::Sensor::BME280) {
    showMeasurement(amostra.humidity, true);
  } else {
    showMeasurement(amostra.temperature, false);
  }
}

const char* sensorName(Climate::Sensor sensor) {
  switch (sensor) {
    case Climate::Sensor::BME280: return "bme280";
    case Climate::Sensor::BMP280: return "bmp280";
    case Climate::Sensor::None: return "indisponivel";
  }
  return "indisponivel";
}

const char* faixaName(Faixa range) {
  switch (range) {
    case Faixa::Dentro: return "dentro";
    case Faixa::Fora: return "fora";
    case Faixa::Indisponivel: return "indisponivel";
  }
  return "indisponivel";
}

void formatMeasurement(char* dest, size_t length, float value) {
  if (!isfinite(value)) {
    snprintf(dest, length, "null");
    return;
  }
  // Formate um decimal sem depender de printf com float no core Arduino.
  const int tenths = lroundf(value * 10.0f);
  const unsigned magnitude = tenths < 0 ? -tenths : tenths;
  snprintf(dest, length, "%s%u.%u", tenths < 0 ? "-" : "", magnitude / 10, magnitude % 10);
}

const char* readingJson() {
  char temperature[12], humidity[12], pressure[12];
  formatMeasurement(temperature, sizeof(temperature), amostra.temperature);
  formatMeasurement(humidity, sizeof(humidity), amostra.humidity);
  formatMeasurement(pressure, sizeof(pressure), amostra.pressureHpa);

  char address[7] = "null";
  if (amostra.address) {
    snprintf(address, sizeof(address), "\"0x%02x\"", static_cast<unsigned>(amostra.address));
  }

  static char json[208];
  snprintf(json, sizeof(json),
           "{\"sequencia\":%lu,\"sensor\":\"%s\",\"endereco\":%s,"
           "\"temperatura\":%s,\"umidade\":%s,\"pressao\":%s,\"faixa\":\"%s\"}",
           static_cast<unsigned long>(sequencia), sensorName(amostra.sensor), address,
           temperature, humidity, pressure, faixaName(faixa));
  return json;
}
} // namespace

void Monitor::begin() {
  Serial.begin(115200);
  Serial.println("\nMonitor Ar Arduino UNO R4 WiFi");
  pinMode(Config::LED_VERDE, OUTPUT);
  pinMode(Config::LED_VERMELHO, OUTPUT);
  digitalWrite(Config::LED_VERDE, LOW);
  digitalWrite(Config::LED_VERMELHO, LOW);
  matrix.begin();
  Climate::begin();
  readClimate();
  lastSampleAt = millis();
  Panel::begin(readingJson);
}

void Monitor::update() {
  const uint32_t now = millis();
  if (now - lastSampleAt >= Config::CLIMA_LEITURA_MS) {
    lastSampleAt = now;
    readClimate();
  }
  Panel::update();
  delay(1);
}
