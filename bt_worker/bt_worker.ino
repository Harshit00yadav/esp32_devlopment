#include <BleCombo.h>   // provides global Keyboard and Mouse objects

// DevKit V1 has no NeoPixel, only a plain LED on GPIO2.
// Colour arguments are kept so the call sites don't change, but are ignored.
void blink(uint16_t duration, uint8_t R, uint8_t G, uint8_t B) {
  /* duration: milliseconds | R, G, B unused on this board */
  digitalWrite(LED_BUILTIN, HIGH);
  delay(duration);
  digitalWrite(LED_BUILTIN, LOW);
}

void moveMouseTo(int dx, int dy) {
  digitalWrite(LED_BUILTIN, HIGH);
  while (dx != 0 || dy != 0) {
    int ddx = dx * (int)random(2, 16) / 100;
    int ddy = dy * (int)random(2, 16) / 100;
    if (ddx == 0 && dx != 0) ddx = (dx > 0) ? 1 : -1;
    if (ddy == 0 && dy != 0) ddy = (dy > 0) ? 1 : -1;
    ddx = constrain(ddx, -127, 127);
    ddy = constrain(ddy, -127, 127);
    Mouse.move(ddx, ddy);
    dx -= ddx;
    dy -= ddy;
    delay(random(25, 50));
  }
  digitalWrite(LED_BUILTIN, LOW);
  delay(500);
}

void tapKey(uint8_t key) {
  Keyboard.press(key);
  delay(random(20, 90));
  Keyboard.release(key);
}

void type_rubish_and_delete() {
  int typed = 0;
  int target = random(4, 16);
  while (typed < target) {
    if (random(0, 10) == 0) delay(random(300, 900));
    char c = (random(0, 6) == 0) ? ' ' : (char)('a' + random(0, 26));
    tapKey(c);
    typed++;
  }
  delay(2000);
  while (typed != 0) {
    tapKey(KEY_BACKSPACE);
    typed--;
  }
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Keyboard.begin();   // starts BLE for both keyboard and mouse
  Mouse.begin();
  randomSeed(esp_random());
  for (int i = 0; i < 10; i++) {
    blink(50, 32, 0, 0);
    delay(250);
  }
  blink(500, 0, 255, 0);
}

void loop() {
  // Do nothing until a host is paired and connected
  if (!Keyboard.isConnected()) {
    delay(500);
    return;
  }
  delay(random(3000, 7000));
  if (!Keyboard.isConnected()) return;

  int dx = random(-250, 250);
  int dy = random(-250, 250);
  moveMouseTo(dx, dy);
  delay(random(2000, 4000));
  moveMouseTo(-dx, -dy);
  if (random(0, 3) == 0) type_rubish_and_delete();
}
