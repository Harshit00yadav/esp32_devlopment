#pragma once

#include "../../module.h"
#include "../../icons.h"

namespace fake_worker {

void begin(Adafruit_SSD1306 &display);
void tick(Adafruit_SSD1306 &display, int delta, bool enter);
void end();

// Module instance
extern const Module fake_worker;

} // namespace fake_worker
