#pragma once

#include "../../config.h"
#include "../../module.h"
#include "../../icons.h"

#include <WiFi.h>
#include <DNSServer.h>
#include <WebServer.h>

namespace rogue_ap_mod {

void begin(Adafruit_SSD1306 &display);
void tick(Adafruit_SSD1306 &display, int delta, bool enter);
void end();

extern const Module rogue_ap;

}
