#include "Monitor.h"

void setup() {
  Monitor::begin();
}

void loop() {
  Monitor::update();
}
