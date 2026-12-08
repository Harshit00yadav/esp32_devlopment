#pragma once
#include <Adafruit_SSD1306.h>
#include "icons.h"

struct Module {
  const char     *name;
  const BitImage *icon;
  void (*begin)(Adafruit_SSD1306 &d);
  void (*tick)(Adafruit_SSD1306 &d);
  void (*end)();
};
