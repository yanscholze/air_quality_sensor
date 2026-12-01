#pragma once

namespace Panel {
// A resposta permanece válida durante o envio pelo servidor.
using ReadingJson = const char* (*)();

void begin(ReadingJson currentReading);
void update();
}
