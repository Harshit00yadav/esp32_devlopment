#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SDA_PIN 8
#define SCK_PIN 9
#define OLED_ADDR 0x3c
#define SCREEN_W 128
#define SCREEN_H 64

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);

void draw_diamond(int cx, int cy, int r, uint16_t color) {
  display.drawLine(cx, cy - r, cx + r, cy, color);
  display.drawLine(cx, cy - r, cx - r, cy, color);
  display.drawLine(cx, cy + r, cx + r, cy, color);
  display.drawLine(cx, cy + r, cx - r, cy, color);
}

void startup_animation() {
  int cx = SCREEN_W / 2, cy = SCREEN_H / 2;
  for (float i=2; i<70; i*=1.25) {
    display.clearDisplay();
    draw_diamond(cx, cy, (int)i, SSD1306_WHITE);
    display.display();
    delay(30);
  }
  display.clearDisplay();
  display.display();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCK_PIN);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("SSD1306 init failed");
    while (true) delay(1000);
  }
  startup_animation();
}

void loop() {
}
