#pragma once

#include <math.h>
#include <stdint.h>

namespace Climate {
enum class Sensor { None, BME280, BMP280 };

struct Sample {
  Sensor sensor = Sensor::None;
  uint8_t address = 0;
  float temperature = NAN;
  float humidity = NAN;
  float pressureHpa = NAN;
};

void begin();
Sample read();
}
