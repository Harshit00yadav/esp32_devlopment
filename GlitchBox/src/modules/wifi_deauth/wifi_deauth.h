#pragma once

#include "../../config.h"
#include "../../module.h"
#include "../../icons.h"

#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_wifi_types.h>
#include <string.h>

namespace wifi_deauth_mod {

void begin(Adafruit_SSD1306 &display);
void tick(Adafruit_SSD1306 &display, int delta, bool enter);
void end();

extern const Module wifi_deauth;

}
