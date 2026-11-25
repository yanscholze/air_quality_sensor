#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "Config.h"

struct Particulas {
  uint16_t pm1 = 0;
  uint16_t pm25 = 0;
  uint16_t pm10 = 0;
};

enum class EstadoPms { Aquecendo, SemDados, Ok };

// Protocolo ativo do PMS5003: 9600 bps, cabeçalho 42 4D e 32 bytes por quadro.
class Pms5003 {
 public:
  void begin(uint32_t now) {
    startedAt_ = now;
  }

  void accept(uint8_t byte, uint32_t now) {
    if (size_ == 0 && byte != 0x42) {
      return;
    }
    if (size_ == 1 && byte != 0x4d) {
      size_ = byte == 0x42 ? 1 : 0;
      return;
    }

    frame_[size_++] = byte;
    if (size_ == 4 && wordAt(2) != 28) {
      resync();
      return;
    }
    if (size_ < sizeof(frame_)) {
      return;
    }

    uint16_t checksum = 0;
    for (size_t i = 0; i < sizeof(frame_) - 2; ++i) {
      checksum += frame_[i];
    }
    if (checksum != wordAt(30)) {
      resync();
      return;
    }

    // O quadro traz campos de calibração CF=1 e de ambiente. Usamos os de ambiente.
    reading_.pm1 = wordAt(10);
    reading_.pm25 = wordAt(12);
    reading_.pm10 = wordAt(14);
    if (!received_ || now - lastFrameAt_ >= Config::PMS_EXPIRACAO_MS) {
      warmingSince_ = now;
      warmedUp_ = false;
    }
    if (now - warmingSince_ >= Config::PMS_AQUECIMENTO_MS) {
      warmedUp_ = true;
    }
    received_ = true;
    lastFrameAt_ = now;
    size_ = 0;
  }

  EstadoPms state(uint32_t now) const {
    if (!received_) {
      return now - startedAt_ < Config::PMS_AQUECIMENTO_MS
          ? EstadoPms::Aquecendo
          : EstadoPms::SemDados;
    }
    if (now - lastFrameAt_ >= Config::PMS_EXPIRACAO_MS) {
      return EstadoPms::SemDados;
    }
    return warmedUp_ ? EstadoPms::Ok : EstadoPms::Aquecendo;
  }

  const Particulas& reading() const {
    return reading_;
  }

 private:
  uint16_t wordAt(size_t index) const {
    return (static_cast<uint16_t>(frame_[index]) << 8) | frame_[index + 1];
  }

  void resync() {
    // Se houve perda de um byte, o próximo cabeçalho pode estar no fim do buffer.
    for (size_t i = 1; i + 1 < size_; ++i) {
      if (frame_[i] == 0x42 && frame_[i + 1] == 0x4d &&
          (i + 3 >= size_ || wordAt(i + 2) == 28)) {
        size_ -= i;
        memmove(frame_, frame_ + i, size_);
        return;
      }
    }
    size_ = frame_[size_ - 1] == 0x42 ? 1 : 0;
    if (size_ == 1) {
      frame_[0] = 0x42;
    }
  }

  uint8_t frame_[32] = {};
  size_t size_ = 0;
  bool received_ = false;
  bool warmedUp_ = false;
  uint32_t startedAt_ = 0;
  uint32_t warmingSince_ = 0;
  uint32_t lastFrameAt_ = 0;
  Particulas reading_;
};
