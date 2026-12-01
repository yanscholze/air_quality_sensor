#pragma once

#include <stdint.h>

namespace Config {
// O sensor usa o I²C principal do UNO R4 WiFi: SDA em A4 e SCL em A5.
constexpr int LED_VERDE = 4;
constexpr int LED_VERMELHO = 5;

// Limites inclusivos em décimos de grau Celsius.
constexpr int TEMPERATURA_MIN_DECIMOS = 180;
constexpr int TEMPERATURA_MAX_DECIMOS = 280;
constexpr uint32_t CLIMA_LEITURA_MS = 3000;

constexpr char WIFI_AP_SSID[] = "MonitorAr-UNO-R4";
constexpr char WIFI_AP_PASSWORD[] = "monitorar123";

// Preencha para usar o roteador de 2,4 GHz. Deixe vazio para usar a rede da placa.
constexpr char WIFI_STA_SSID[] = "";
constexpr char WIFI_STA_PASSWORD[] = "";
}
