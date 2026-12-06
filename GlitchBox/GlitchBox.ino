#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "icons.h"

// ------------[ DISPLAY ]----------------
#define SDA_PIN             8
#define SCK_PIN             9
#define OLED_ADDR           0x3c
#define SCREEN_W            128
#define SCREEN_H            64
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
volatile uint8_t enc_state=0;
volatile int32_t enc_raw=0;
const char* modules[] = {
  "Fake-worker",
  "HIDucky",
};
const BitImage* module_icons[] {
  &worker,
  &hiducky
};

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);

void IRAM_ATTR encode_isr() {
  uint8_t curr = (digitalRead(CLK_PIN) << 1) | digitalRead(DT_PIN);
  enc_state = ((enc_state << 2) | curr) & 0x0f;
  enc_raw += ENC_TABLE[enc_state];
}

static int32_t floor_div(int32_t a, int32_t b) {
  int32_t q = a/b;
  if ((a%b!=0) && ((a<0) != (b<0))) q--;
  return q;
}

void draw_diamond(int cx, int cy, int r, uint16_t color) {
  display.drawLine(cx, cy - r, cx + r, cy, color);
  display.drawLine(cx, cy - r, cx - r, cy, color);
  display.drawLine(cx, cy + r, cx + r, cy, color);
  display.drawLine(cx, cy + r, cx - r, cy, color);
}

void startup_animation() {
  display.clearDisplay();
  display.drawBitmap(32, 0, skull.img, skull.width, skull.height, SSD1306_WHITE);
  display.display();
  delay(1000);
  int cx = SCREEN_W / 2, cy = SCREEN_H / 2;
  for (float i=2; i<70; i*=1.25) {
    draw_diamond(cx, cy, (int)i, SSD1306_WHITE);
    display.display();
    delay(30);
  }
  display.clearDisplay();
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
  enc_state = (digitalRead(CLK_PIN)<<1) | digitalRead(DT_PIN);
  attachInterrupt(digitalPinToInterrupt(CLK_PIN), encode_isr, CHANGE);
  attachInterrupt(digitalPinToInterrupt(DT_PIN), encode_isr, CHANGE);
  static_assert(sizeof(modules) / sizeof(modules[0]) ==
              sizeof(module_icons) / sizeof(module_icons[0]),
              "modules and module_icons must have the same length");
}

void loop() {
  static int32_t lastCount=INT32_MIN;
  static int lastSw=-1;
  static int module_count = sizeof(modules)/sizeof(char*);
  noInterrupts();
  int32_t raw=enc_raw;
  interrupts();
  int32_t count=floor_div(raw, STEPS_PER_DETENT);
  count = ((count % module_count) + module_count) % module_count;
  int sw=digitalRead(SW_PIN);
  if (count==lastCount && sw==lastSw) return;
  lastCount = count;
  lastSw = sw;
  display.clearDisplay();
  display.setCursor(0, 0);
  display.printf("module:: %s", modules[count]);
  display.drawBitmap(48, 16, module_icons[count]->img, module_icons[count]->width, module_icons[count]->height, SSD1306_WHITE);
  for (int i=0; i<module_count; i++) {
    if (i == count) {
      display.drawCircle(MII_START_X + (MII_SEPERATION * i), MII_START_Y, MII_HILIGHT_RADIUS, SSD1306_WHITE);
    }
    display.fillCircle(MII_START_X + (MII_SEPERATION * i), MII_START_Y, MII_RADIUS, SSD1306_WHITE);
  }
  if (sw == LOW) {
    display.setCursor(4, 44);
    display.print("Encoder SW pressed");
  }
  display.display();
}
