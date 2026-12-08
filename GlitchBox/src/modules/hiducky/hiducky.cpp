#include "hiducky.h"

namespace hiducky_mod {

void begin(Adafruit_SSD1306 &display) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("HIDucky");
  display.println("USB HID Tool");
  display.display();
}

void tick(Adafruit_SSD1306 &display) {
  static uint32_t last_update = 0;
  static int state = 0;

  if (millis() - last_update > 1000) {
    last_update = millis();
    state = (state + 1) % 3;

    display.fillRect(0, 16, 128, 48, SSD1306_BLACK);
    display.setCursor(0, 16);
    switch (state) {
      case 0:
        display.println("Ready");
        display.println("Press encoder");
        display.println("to execute");
        break;
      case 1:
        display.println("Armed...");
        display.println("Waiting for");
        display.println("trigger");
        break;
      case 2:
        display.println("Executing");
        display.println("payload...");
        break;
    }
    display.display();
  }
}

void end() {
  // Cleanup if needed
}

// Module instance
const Module hiducky = {
  "HIDucky",
  &::hiducky,  // Use global namespace for the icon
  hiducky_mod::begin,
  hiducky_mod::tick,
  hiducky_mod::end
};

} // namespace hiducky_mod