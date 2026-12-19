#include "hiducky.h"
#include "USB.h"
#include "USBHIDKeyboard.h"

namespace hiducky_mod {
USBHIDKeyboard Keyboard;

static bool sent = false;
static unsigned long startMs = 0;
static const unsigned long ENUM_DELAY_MS = 3000;

void begin(Adafruit_SSD1306 &display) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("HIDucky");
  display.println("USB HID Tool");
  display.println("Initializing USB...");
  display.display();

  Keyboard.begin();
  USB.begin();

  sent = false;
  startMs = millis();
}

void tick(Adafruit_SSD1306 &display, int delta, bool enter) {
  const int W = infected.width, H = infected.height, ROW = (W + 7) / 8;
  if (sent || millis() - startMs < ENUM_DELAY_MS) return;
  Keyboard.print("Security is myth");
  sent = true;
	display.clearDisplay();
  for (int f = 0; f < 19; f++) {
    display.clearDisplay();
    for (int y = 0, h; y < H; y += h) {
      h = min((int)random(2, 10), H - y);
      int dx = (random(100) < 20 + f * 3) ? random(-6 - f, 7 + f) : 0;
      display.drawBitmap(32 + dx, y, infected.img + y * ROW, W, h, SSD1306_WHITE);
    }
    for (int i = random(4); i > 0; i--)
      display.drawFastHLine(random(SCREEN_W), random(SCREEN_H), random(8, 48),
                            random(2) ? SSD1306_WHITE : SSD1306_BLACK);
    display.invertDisplay(random(100) < 12);
    display.display();
    delay(random(30, 80));
  }

  display.invertDisplay(false);
  display.clearDisplay();
  display.drawBitmap(32, 0, infected.img, W, H, SSD1306_WHITE);
  display.display();
  delay(750);
}

void end() {
  Keyboard.releaseAll();
}

const Module hiducky = {
  "HIDucky",
  &::hiducky,
  hiducky_mod::begin,
  hiducky_mod::tick,
  hiducky_mod::end
};
}
