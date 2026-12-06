#include <Wire.h>

#define PIN_SW 15
#define PIN_DT 7
#define PIN_CLK 6

int counter = 0;
uint8_t prevState = 0;
bool lastBtn = HIGH;
unsigned long lastBtnTime = 0;
const int8_t re_table[16] = {
   0, -1,  1,  0,
   1,  0,  0, -1,
  -1,  0,  0,  1,
   0,  1, -1,  0
};

void setup() {
  Serial.begin(115200);
  pinMode(PIN_SW, INPUT_PULLUP);
  pinMode(PIN_DT, INPUT_PULLUP);
  pinMode(PIN_CLK, INPUT_PULLUP);
  prevState = (digitalRead(PIN_CLK) << 1) | digitalRead(PIN_DT);
  Serial.println("KY-040 test ready. Turn the knob or press it.");
}

void loop() {
  uint8_t curr = (digitalRead(PIN_CLK) << 1) | digitalRead(PIN_DT);
  if (curr != prevState) {
    int8_t dir = re_table[(prevState << 2) | curr];
    prevState = curr;
    if (dir != 0) {
      counter += dir;
      Serial.printf("%s  count = %d\n", dir > 0 ? "CW " : "CCW", counter);
    }
  }
  // Button (active LOW), debounced
  bool btn = digitalRead(PIN_SW);
  if (btn != lastBtn && millis() - lastBtnTime > 30) {
    lastBtnTime = millis();
    lastBtn = btn;
    Serial.println(btn == LOW ? "Button PRESSED" : "Button RELEASED");
  }
}
