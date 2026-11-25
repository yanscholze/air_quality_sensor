#pragma once

#include <RTClib.h>
#include <optional>

namespace Clock {
std::optional<DateTime> read();
bool adjust(const DateTime& value);
}
