#include <Wire.h>

#include "Clock.h"

namespace {
constexpr uint8_t RTC_ADDRESS = 0x68;
constexpr uint8_t TIME_REGISTER = 0x00;
constexpr uint8_t STATUS_REGISTER = 0x0f;
constexpr uint8_t OSCILLATOR_STOPPED = 0x80;
constexpr uint8_t ENABLE_32_KHZ = 0x08;
constexpr uint8_t ALARM_FLAGS = 0x03;

bool readRegisters(uint8_t firstRegister, uint8_t* data, size_t length) {
  Wire.beginTransmission(RTC_ADDRESS);
  Wire.write(firstRegister);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(RTC_ADDRESS, length) != length) {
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

bool writeRegisters(uint8_t firstRegister, const uint8_t* data, size_t length) {
  Wire.beginTransmission(RTC_ADDRESS);
  Wire.write(firstRegister);
  Wire.write(data, length);
  return Wire.endTransmission() == 0;
}

int decodeBcd(uint8_t value) {
  const int tens = value >> 4;
  const int units = value & 0x0f;
  return tens <= 9 && units <= 9 ? 10 * tens + units : -1;
}

uint8_t encodeBcd(uint8_t value) {
  return ((value / 10) << 4) | (value % 10);
}

int decodeHours(uint8_t value) {
  if (value & 0x80) {
    return -1;
  }
  if (!(value & 0x40)) {
    return decodeBcd(value);
  }
  // Um módulo ajustado anteriormente pode estar no modo de 12 horas.
  const int hour12 = decodeBcd(value & 0x1f);
  if (hour12 < 1 || hour12 > 12) {
    return -1;
  }
  return hour12 % 12 + ((value & 0x20) ? 12 : 0);
}
} // namespace

std::optional<DateTime> Clock::read() {
  uint8_t status;
  uint8_t calendar[7];
  if (!readRegisters(STATUS_REGISTER, &status, sizeof(status)) ||
      (status & OSCILLATOR_STOPPED) ||
      !readRegisters(TIME_REGISTER, calendar, sizeof(calendar))) {
    return std::nullopt;
  }

  // O DS3231 usa BCD. Só construímos a data após validar os campos e o século.
  const int seconds = decodeBcd(calendar[0]);
  const int minutes = decodeBcd(calendar[1]);
  const int hours = decodeHours(calendar[2]);
  const int day = decodeBcd(calendar[4]);
  const int month = decodeBcd(calendar[5]);
  const int year = decodeBcd(calendar[6]);
  if (seconds < 0 || seconds > 59 || minutes < 0 || minutes > 59 ||
      hours < 0 || hours > 23 || day < 1 || day > 31 ||
      month < 1 || month > 12 || year < 0) {
    return std::nullopt;
  }

  const DateTime candidate(2000 + year, month, day, hours, minutes, seconds);
  if (!candidate.isValid()) {
    return std::nullopt;
  }
  return candidate;
}

bool Clock::adjust(const DateTime& value) {
  const uint8_t calendar[] = {
      encodeBcd(value.second()),
      encodeBcd(value.minute()),
      encodeBcd(value.hour()),
      static_cast<uint8_t>(value.dayOfTheWeek() + 1),
      encodeBcd(value.day()),
      encodeBcd(value.month()),
      encodeBcd(value.year() - 2000),
  };
  uint8_t status;
  if (!writeRegisters(TIME_REGISTER, calendar, sizeof(calendar)) ||
      !readRegisters(STATUS_REGISTER, &status, sizeof(status))) {
    return false;
  }

  // Limpe OSF após ajustar as horas, preservando quaisquer flags de alarme.
  status = (status & ENABLE_32_KHZ) | ALARM_FLAGS;
  return writeRegisters(STATUS_REGISTER, &status, sizeof(status));
}
