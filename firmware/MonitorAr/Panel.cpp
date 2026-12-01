#include <Arduino.h>
#include <WiFiS3.h>
#include <optional>
#include <string.h>

#include "Config.h"
#include "DashboardPage.h"
#include "Panel.h"

namespace {
constexpr uint32_t NETWORK_CHECK_MS = 1000;
constexpr uint32_t NETWORK_RETRY_MS = 15000;
constexpr uint32_t STA_TIMEOUT_MS = 8000;
constexpr uint32_t HTTP_POLL_MS = 15;
constexpr uint32_t HTTP_REQUEST_TIMEOUT_MS = 2000;
constexpr uint32_t HTTP_SEND_TIMEOUT_MS = 5000;
constexpr size_t HTTP_REQUEST_LIMIT = 4096;
constexpr size_t HTTP_SEND_CHUNK = 512;

enum class NetworkMode { Offline, AccessPoint, Station };

struct Exchange {
  char requestLine[160] = {};
  size_t lineLength = 0;
  size_t bytesReceived = 0;
  bool readingHeaders = false;
  bool headerLineHasText = false;
  uint32_t startedAt = 0;

  const uint8_t* body = nullptr;
  size_t bodyRemaining = 0;
};

WiFiServer server(80);
std::optional<WiFiClient> client;
Exchange exchange;
Panel::ReadingJson readingJson;
NetworkMode networkMode = NetworkMode::Offline;
uint32_t lastNetworkCheck = 0;
uint32_t lastNetworkAttempt = 0;
uint32_t lastStationHealthy = 0;
uint32_t lastHttpPoll = 0;
IPAddress stationAddress(0, 0, 0, 0);

void closeClient() {
  if (client) {
    if (*client) {
      client->stop();
    }
    client.reset();
  }
  exchange = {};
}

void beginResponse(const char* status, const char* contentType, const char* extraHeaders,
                   const uint8_t* body, size_t length) {
  char header[220];
  const int size = snprintf(header, sizeof(header),
                            "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %lu\r\n"
                            "Cache-Control: no-store\r\nConnection: close\r\n%s\r\n",
                            status, contentType, static_cast<unsigned long>(length), extraHeaders);
  if (size <= 0 || size >= static_cast<int>(sizeof(header)) ||
      client->write(reinterpret_cast<const uint8_t*>(header), size) != static_cast<size_t>(size) ||
      length == 0) {
    closeClient();
    return;
  }
  exchange.body = body;
  exchange.bodyRemaining = length;
  exchange.startedAt = millis();
}

void sendText(const char* status, const char* text, const char* extraHeaders = "") {
  beginResponse(status, "text/plain; charset=utf-8", extraHeaders,
                reinterpret_cast<const uint8_t*>(text), strlen(text));
}

void respond() {
  char* methodEnd = strchr(exchange.requestLine, ' ');
  if (!methodEnd) {
    sendText("400 Bad Request", "Requisição inválida.\n");
    return;
  }
  *methodEnd = '\0';
  char* path = methodEnd + 1;
  char* version = strchr(path, ' ');
  if (!version) {
    sendText("400 Bad Request", "Requisição inválida.\n");
    return;
  }
  *version++ = '\0';
  if (path[0] != '/' || (strcmp(version, "HTTP/1.1") && strcmp(version, "HTTP/1.0"))) {
    sendText("400 Bad Request", "Requisição inválida.\n");
    return;
  }
  if (strcmp(exchange.requestLine, "GET") != 0) {
    sendText("405 Method Not Allowed", "Use GET.\n", "Allow: GET\r\n");
    return;
  }
  if (char* query = strchr(path, '?')) {
    *query = '\0';
  }

  if (strcmp(path, "/") == 0) {
    beginResponse("200 OK", "text/html; charset=utf-8", "Content-Encoding: gzip\r\n",
                  DASHBOARD_GZIP, DASHBOARD_GZIP_SIZE);
  } else if (strcmp(path, "/api/leitura") == 0) {
    const char* json = readingJson();
    beginResponse("200 OK", "application/json; charset=utf-8", "",
                  reinterpret_cast<const uint8_t*>(json), strlen(json));
  } else if (strcmp(path, "/favicon.ico") == 0) {
    constexpr char response[] = "HTTP/1.1 204 No Content\r\nConnection: close\r\n\r\n";
    client->write(reinterpret_cast<const uint8_t*>(response), sizeof(response) - 1);
    closeClient();
  } else {
    sendText("404 Not Found", "Página não encontrada.\n");
  }
}

// Retorna true ao terminar de ler e selecionar uma resposta.
bool collectByte(uint8_t byte) {
  if (++exchange.bytesReceived > HTTP_REQUEST_LIMIT) {
    sendText("431 Request Header Fields Too Large", "Cabeçalhos muito grandes.\n");
    return true;
  }
  if (byte == '\r') {
    return false;
  }
  if (exchange.readingHeaders) {
    if (byte != '\n') {
      exchange.headerLineHasText = true;
    } else if (exchange.headerLineHasText) {
      exchange.headerLineHasText = false;
    } else {
      respond();
      return true;
    }
    return false;
  }
  if (byte == '\n') {
    exchange.requestLine[exchange.lineLength] = '\0';
    exchange.readingHeaders = true;
  } else if (byte < 0x20 || byte >= 0x7f) {
    sendText("400 Bad Request", "Requisição inválida.\n");
    return true;
  } else if (exchange.lineLength == sizeof(exchange.requestLine) - 1) {
    sendText("414 URI Too Long", "Endereço muito longo.\n");
    return true;
  } else {
    exchange.requestLine[exchange.lineLength++] = static_cast<char>(byte);
  }
  return false;
}

void sendNextChunk() {
  // Cada write é uma transferência pelo modem WiFiS3.
  const size_t chunk = exchange.bodyRemaining < HTTP_SEND_CHUNK
      ? exchange.bodyRemaining
      : HTTP_SEND_CHUNK;
  const size_t written = client->write(exchange.body, chunk);
  if (written == 0 || written > chunk) {
    closeClient();
    return;
  }
  exchange.body += written;
  exchange.bodyRemaining -= written;
  if (exchange.bodyRemaining == 0) {
    closeClient();
  }
}

void updateHttp(uint32_t now) {
  if (!server || now - lastHttpPoll < HTTP_POLL_MS) {
    return;
  }
  lastHttpPoll = now;
  if (!client) {
    // available() espera que haja dados, evitando ocupar o atendimento com conexões ociosas.
    client.emplace(server.available());
    if (!*client) {
      closeClient();
      return;
    }
    exchange.startedAt = millis();
  }

  const bool sending = exchange.body != nullptr;
  const uint32_t timeout = sending ? HTTP_SEND_TIMEOUT_MS : HTTP_REQUEST_TIMEOUT_MS;
  if (millis() - exchange.startedAt >= timeout) {
    closeClient();
    return;
  }
  if (sending) {
    sendNextChunk();
    return;
  }
  const int available = client->available();
  if (available <= 0) {
    return;
  }
  uint8_t bytes[256];
  const size_t limit = static_cast<size_t>(available) < sizeof(bytes)
      ? static_cast<size_t>(available)
      : sizeof(bytes);
  const int count = client->read(bytes, limit);
  for (int i = 0; i < count; ++i) {
    if (collectByte(bytes[i])) {
      return;
    }
  }
}

void startServer() {
  lastNetworkAttempt = millis();
  server.begin();
  if (!server) {
    Serial.println("Servidor web indisponível. Nova tentativa em 15 s.");
  }
}

void startAccessPoint() {
  lastNetworkAttempt = millis();
  // O endereço padrão de beginAP() no UNO R4 WiFi é 192.168.4.1.
  if (WiFi.beginAP(Config::WIFI_AP_SSID, Config::WIFI_AP_PASSWORD) != WL_AP_LISTENING) {
    Serial.println("Falha ao iniciar a rede do Arduino. Nova tentativa em 15 s.");
    return;
  }
  networkMode = NetworkMode::AccessPoint;
  Serial.print("Rede ");
  Serial.print(Config::WIFI_AP_SSID);
  Serial.print(": http://");
  Serial.println(WiFi.localIP());
  startServer();
}

void checkStation(uint32_t now) {
  if (WiFi.status() == WL_CONNECTED) {
    lastStationHealthy = now;
    const IPAddress address = WiFi.localIP();
    if (address != stationAddress && address != IPAddress(0, 0, 0, 0)) {
      stationAddress = address;
      Serial.print("Wi-Fi do roteador: http://");
      Serial.println(stationAddress);
    }
    return;
  }
  if (now - lastStationHealthy >= STA_TIMEOUT_MS) {
    Serial.println("Wi-Fi do roteador desconectado. Iniciando rede própria do Arduino.");
    closeClient();
    server.end();
    WiFi.disconnect();
    networkMode = NetworkMode::Offline;
    startAccessPoint();
  }
}

void updateNetwork(uint32_t now) {
  if (now - lastNetworkCheck < NETWORK_CHECK_MS) {
    return;
  }
  lastNetworkCheck = now;
  if (networkMode == NetworkMode::Station) {
    checkStation(now);
  }
  if (millis() - lastNetworkAttempt >= NETWORK_RETRY_MS) {
    if (networkMode == NetworkMode::Offline) {
      startAccessPoint();
    } else if (!server) {
      startServer();
    }
  }
}
} // namespace

void Panel::begin(ReadingJson currentReading) {
  readingJson = currentReading;
  if (Config::WIFI_STA_SSID[0]) {
    WiFi.setTimeout(STA_TIMEOUT_MS);
    const int status = Config::WIFI_STA_PASSWORD[0]
        ? WiFi.begin(Config::WIFI_STA_SSID, Config::WIFI_STA_PASSWORD)
        : WiFi.begin(Config::WIFI_STA_SSID);
    if (status == WL_CONNECTED) {
      networkMode = NetworkMode::Station;
      checkStation(millis());
      startServer();
      return;
    }
    Serial.println("Wi-Fi do roteador indisponível. Iniciando rede própria do Arduino.");
    WiFi.disconnect();
  }
  startAccessPoint();
}

void Panel::update() {
  updateNetwork(millis());
  updateHttp(millis());
}
