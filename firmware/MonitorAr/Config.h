#pragma once

#include <stdint.h>

// Pinagem de referência: ESP32 DevKit com ESP32-WROOM-32, sem PSRAM.
namespace Config {
constexpr int SPI_SCK = 18;
constexpr int SPI_MISO = 19;
constexpr int SPI_MOSI = 23;

constexpr int TFT_CS = 27;
constexpr int TFT_DC = 26;
constexpr int TFT_RST = 25;
constexpr bool TFT_ENABLED = true;
constexpr uint32_t TFT_SPI_HZ = 16000000;

constexpr int SD_CS = 13;
constexpr uint32_t SD_SPI_HZ = 4000000;

constexpr int I2C_SDA = 21;
constexpr int I2C_SCL = 22;
constexpr int AM2302_DATA = 32;
constexpr int PMS_RX = 16; // Conectar ao TX do PMS5003.

constexpr int LED_VERDE = 33;
constexpr int LED_AMARELO = 14;
constexpr int LED_VERMELHO = 4;
constexpr int BUZZER = 17; // Buzzer ativo acionado por transistor, em nível alto.
constexpr int BOTAO = 34;  // Resistor externo de 10 kΩ para 3,3 V.

constexpr char WIFI_AP_SSID[] = "MonitorAr-ESP32";
constexpr char WIFI_AP_PASSWORD[] = "monitorar32";

// Preencha somente para acessar também por uma rede Wi-Fi de 2,4 GHz.
constexpr char WIFI_STA_SSID[] = "";
constexpr char WIFI_STA_PASSWORD[] = "";

constexpr uint32_t AMOSTRA_MS = 3000;
constexpr uint32_t REGISTRO_MS = 15000;
constexpr uint32_t PMS_AQUECIMENTO_MS = 30000;
constexpr uint32_t PMS_EXPIRACAO_MS = 12000;

// Limiares do protótipo para leituras instantâneas de PM2.5, em µg/m³.
constexpr uint16_t LIMIAR_ATENCAO = 15;
constexpr uint16_t LIMIAR_ALTA = 35;
}
