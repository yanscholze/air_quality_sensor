#include <Arduino.h>
#include <Adafruit_BME280.h>
#include <Adafruit_BMP280.h>
#include <Wire.h>

#include "Climate.h"

namespace {
using Climate::Sensor;

constexpr uint8_t ADDRESSES[] = {0x76, 0x77};
constexpr uint8_t CHIP_ID_REGISTER = 0xd0;
constexpr uint8_t CALIBRATION_REGISTER = 0x88;
constexpr uint8_t STATUS_REGISTER = 0xf3;
constexpr uint8_t CONTROL_REGISTER = 0xf4;
constexpr uint8_t DATA_REGISTER = 0xf7;
constexpr uint8_t BME280_ID = 0x60;
constexpr uint8_t CALIBRATION_BUSY = 0x01;
constexpr uint8_t NORMAL_MODE = 0x03;

struct Device {
  Sensor sensor = Sensor::None;
  uint8_t address = 0;
  uint8_t id = 0;
};

bool readRegisters(uint8_t address, uint8_t firstRegister, uint8_t* data, size_t length) {
  Wire.beginTransmission(address);
  Wire.write(firstRegister);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(address, length) != length) {
    return false;
  }
  for (size_t i = 0; i < length; ++i) {
    const int byte = Wire.read();
    if (byte < 0) {
      return false;
    }
    data[i] = static_cast<uint8_t>(byte);
  }
  return true;
}

int chipId(uint8_t address) {
  uint8_t result;
  return readRegisters(address, CHIP_ID_REGISTER, &result, 1) ? result : -1;
}

bool validCalibration(uint8_t address) {
  uint8_t regStatus;
  uint8_t coefficients[8];
  if (!readRegisters(address, STATUS_REGISTER, &regStatus, 1) ||
      (regStatus & CALIBRATION_BUSY) ||
      !readRegisters(address, CALIBRATION_REGISTER, coefficients, sizeof(coefficients))) {
    return false;
  }
  // T1 e P1 são os primeiros coeficientes de temperatura e pressão.
  const uint16_t t1 = coefficients[0] | (coefficients[1] << 8);
  const uint16_t p1 = coefficients[6] | (coefficients[7] << 8);
  return t1 != 0 && t1 != 0xffff && p1 != 0 && p1 != 0xffff;
}

class Bme280 : public Adafruit_BME280 {
 public:
  bool start(uint8_t address) {
    delete i2c_dev;
    i2c_dev = new Adafruit_I2CDevice(address, &Wire);
    if (!i2c_dev->begin() || !validCalibration(address)) {
      return false;
    }
    // O begin() da biblioteca espera indefinidamente por calibração.
    // Reuse a leitura dos coeficientes e configure sem reiniciar o sensor.
    _sensorID = BME280_ID;
    readCoefficients();
    setSampling(MODE_NORMAL, SAMPLING_X2, SAMPLING_X2, SAMPLING_X2, FILTER_X2, STANDBY_MS_500);
    delay(25); // Primeira conversão com a sobreamostragem selecionada.
    return true;
  }
};

Bme280 bme;
Adafruit_BMP280 bmp(&Wire);
Device active;

bool operational(const Device& device) {
  if (device.sensor == Sensor::None || chipId(device.address) != device.id) {
    return false;
  }
  uint8_t control;
  return readRegisters(device.address, CONTROL_REGISTER, &control, 1) &&
         (control & 0x03) == NORMAL_MODE;
}

Device detect() {
  for (const uint8_t address : ADDRESSES) {
    const int id = chipId(address);
    Device candidate;
    if (id == BME280_ID && bme.start(address)) {
      candidate = {Sensor::BME280, address, BME280_ID};
    } else if (id >= 0x56 && id <= 0x58 && validCalibration(address) && bmp.begin(address, id)) {
      candidate = {Sensor::BMP280, address, static_cast<uint8_t>(id)};
    }
    if (operational(candidate)) {
      Serial.print("Sensor ");
      Serial.print(candidate.sensor == Sensor::BME280 ? "BME280" : "BMP280");
      Serial.print(" detectado em 0x");
      Serial.print(candidate.address, HEX);
      Serial.println(".");
      return candidate;
    }
  }
  return {};
}

float validate(float value, float min, float max) {
  return value >= min && value <= max ? value : NAN;
}
} // namespace

void Climate::begin() {
  Wire.begin();
  Wire.setWireTimeout(20000);
}

Climate::Sample Climate::read() {
  if (!operational(active)) {
    active = detect();
  }
  if (active.sensor == Sensor::None) {
    return {};
  }

  // Confirme a transferência do bloco antes de usar os valores compensados.
  const bool hasHumidity = active.sensor == Sensor::BME280;
  uint8_t raw[8];
  if (!readRegisters(active.address, DATA_REGISTER, raw, hasHumidity ? 8 : 6)) {
    active = {};
    return {};
  }

  Sample result;
  result.sensor = active.sensor;
  result.address = active.address;
  result.temperature = validate(hasHumidity ? bme.readTemperature() : bmp.readTemperature(),
                                -40.0f, 85.0f);
  if (isfinite(result.temperature)) {
    const float hpa = (hasHumidity ? bme.readPressure() : bmp.readPressure()) / 100.0f;
    result.pressureHpa = validate(hpa, 300.0f, 1100.0f);
    if (hasHumidity) {
      result.humidity = validate(bme.readHumidity(), 0.0f, 100.0f);
    }
  }

  if (chipId(active.address) != active.id) {
    active = {};
    return {};
  }
  return result;
}
