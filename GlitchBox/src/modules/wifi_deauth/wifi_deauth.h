#pragma once

#include "../../config.h"
#include "../../module.h"
#include "../../icons.h"

namespace wifi_deauth_mod {

void begin(Adafruit_SSD1306 &display);
void tick(Adafruit_SSD1306 &display);
void end();

extern const Module wifi_deauth;

}
