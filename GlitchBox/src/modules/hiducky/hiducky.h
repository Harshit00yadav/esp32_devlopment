#pragma once

#include "../../config.h"
#include "../../module.h"
#include "../../icons.h"

namespace hiducky_mod {

void begin(Adafruit_SSD1306 &display);
void tick(Adafruit_SSD1306 &display, int delta, bool enter);
void end();

// Module instance
extern const Module hiducky;

} // namespace hiducky_mod
