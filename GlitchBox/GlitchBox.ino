#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "src/icons.h"
#include "src/registry.h"

// ------------[ DISPLAY ]----------------
#define SDA_PIN             8
#define SCK_PIN             9
#define OLED_ADDR           0x3c
#define SCREEN_W            128
#define SCREEN_H            64
#define I2C_CLOCK_HZ        1000000UL
// ------------[ ROTARY ENCODER ]---------
#define CLK_PIN             6
#define DT_PIN              7
#define SW_PIN              15
#define STEPS_PER_DETENT    2

//---------[ MODULE INDEX INDICATOR]------
#define MII_RADIUS          2
#define MII_HILIGHT_RADIUS  (MII_RADIUS + 3)
#define MII_SEPERATION      (MII_HILIGHT_RADIUS * 3)
#define MII_START_X         (MII_HILIGHT_RADIUS + 2)
#define MII_START_Y         (SCREEN_H - (MII_HILIGHT_RADIUS + 2))

static const int8_t ENC_TABLE[16] = {
  0, -1, 1, 0,
  1, 0, 0, -1,
  -1, 0, 0, 1,
  0, 1, -1, 0,
};
volatile uint8_t enc_state = 0;
volatile int32_t enc_raw = 0;

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1, I2C_CLOCK_HZ, I2C_CLOCK_HZ);

int current_module = 0;
bool module_running = false;

void IRAM_ATTR encode_isr() {
  uint8_t curr = (digitalRead(CLK_PIN) << 1) | digitalRead(DT_PIN);
  enc_state = ((enc_state << 2) | curr) & 0x0f;
  enc_raw += ENC_TABLE[enc_state];
}

static int32_t floor_div(int32_t a, int32_t b) {
  int32_t q = a / b;
  if ((a % b != 0) && ((a < 0) != (b < 0))) q--;
  return q;
}

void startup_animation() {
  const int W = skull.width, H = skull.height, ROW = (W + 7) / 8;

  for (int f = 0; f < 19; f++) {
    display.clearDisplay();
    for (int y = 0, h; y < H; y += h) {
      h = min((int)random(2, 10), H - y);
      int dx = (random(100) < 20 + f * 3) ? random(-6 - f, 7 + f) : 0;
      display.drawBitmap(32 + dx, y, skull.img + y * ROW, W, h, SSD1306_WHITE);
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
  display.drawBitmap(32, 0, skull.img, W, H, SSD1306_WHITE);
  display.display();
  delay(750);

  for (int f = 0; f < 19; f++) {
    display.clearDisplay();
    for (int y = 0, h; y < H; y += h) {
      h = min((int)random(2, 10), H - y);
      int dx = (random(100) < 20 + f * 3) ? random(-6 - f, 7 + f) : 0;
      display.drawBitmap(32 + dx, y, skull.img + y * ROW, W, h, SSD1306_WHITE);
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
  display.display();
}

void draw_module_selector() {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.printf("module:: %s", MODULES[current_module]->name);
  display.drawBitmap(48, 16, MODULES[current_module]->icon->img, MODULES[current_module]->icon->width, MODULES[current_module]->icon->height, SSD1306_WHITE);
  for (int i = 0; i < MODULE_COUNT; i++) {
    if (i == current_module) {
      display.drawCircle(MII_START_X + (MII_SEPERATION * i), MII_START_Y, MII_HILIGHT_RADIUS, SSD1306_WHITE);
    }
    display.fillCircle(MII_START_X + (MII_SEPERATION * i), MII_START_Y, MII_RADIUS, SSD1306_WHITE);
  }
  display.display();
}

void setup() {
  Serial.begin(115200);

  pinMode(CLK_PIN, INPUT_PULLUP);
  pinMode(DT_PIN, INPUT_PULLUP);
  pinMode(SW_PIN, INPUT_PULLUP);

  Wire.begin(SDA_PIN, SCK_PIN);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("SSD1306 init failed");
    while (true) delay(1000);
  }
  startup_animation();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  enc_state = (digitalRead(CLK_PIN) << 1) | digitalRead(DT_PIN);
  attachInterrupt(digitalPinToInterrupt(CLK_PIN), encode_isr, CHANGE);
  attachInterrupt(digitalPinToInterrupt(DT_PIN), encode_isr, CHANGE);

  static_assert(MODULE_COUNT > 0, "At least one module required");
  draw_module_selector();
}

void loop() {
  static int32_t lastCount = INT32_MIN;
  static int lastSw = -1;

  noInterrupts();
  int32_t raw = enc_raw;
  interrupts();
  int32_t count = floor_div(raw, STEPS_PER_DETENT);
  count = ((count % MODULE_COUNT) + MODULE_COUNT) % MODULE_COUNT;
  int sw = digitalRead(SW_PIN);

  if (!module_running) {
    // Module selection mode
    if (count != lastCount) {
      current_module = count;
      draw_module_selector();
    }
    if (sw == LOW && lastSw == HIGH) {
      // Start selected module
      module_running = true;
      MODULES[current_module]->begin(display);
    }
    lastCount = count;
    lastSw = sw;
  } else {
    // Module running mode
    if (sw == LOW && lastSw == HIGH) {
      // Stop module and return to selector
      MODULES[current_module]->end();
      module_running = false;
      draw_module_selector();
    } else {
      // Run module tick
      MODULES[current_module]->tick(display);
    }
    lastSw = sw;
  }
}
