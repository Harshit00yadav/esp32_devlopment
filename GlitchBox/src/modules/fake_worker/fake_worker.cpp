#include "fake_worker.h"
#include "USB.h"
#include "USBHIDMouse.h"
#include "USBHIDKeyboard.h"

namespace fake_worker {

USBHIDMouse Mouse;
USBHIDKeyboard Keyboard;

bool usb_initialized = false;

// State machine - allocated in begin(), freed in end()
struct StateMachine {
  enum State {
    IDLE,
    WAIT_NEXT_ACTION,
    MOVING_OUT,
    MOVING_BACK,
    TYPING
  } state = IDLE;

  uint32_t last_action_time = 0;
  uint32_t next_action_delay = 0;
  int target_dx = 0, target_dy = 0;
  int current_dx = 0, current_dy = 0;
  int typed_count = 0;
  int type_target = 0;
  uint32_t last_step_time = 0;
	uint32_t pause_start = 0;
  char status_msg[32] = "";
} *sm = nullptr;

void blink(uint8_t duration, uint8_t R, uint8_t G, uint8_t B) {
  neopixelWrite(RGB_BUILTIN, R, G, B);
  delay(duration);
  neopixelWrite(RGB_BUILTIN, 0, 0, 0);
}

void tapKey(uint8_t key) {
  Keyboard.press(key);
  delay(random(20, 90));
  Keyboard.release(key);
}

void begin(Adafruit_SSD1306 &display) {
  // Fresh allocation each run
  sm = new StateMachine();

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Fake Worker");
  display.println("USB HID Active");
  display.display();

  if (!usb_initialized) {
    Mouse.begin();
    Keyboard.begin();
    USB.begin();
    randomSeed(esp_random());
    usb_initialized = true;

    for (int i = 0; i < 10; i++) {
      blink(50, 32, 0, 0);
      delay(250);
    }
    blink(500, 0, 255, 0);
  }

  // Initialize fresh state
  sm->state = StateMachine::WAIT_NEXT_ACTION;
  sm->last_action_time = millis();
  sm->next_action_delay = random(3000, 7000);
  strcpy(sm->status_msg, "Starting...");
}

void tick(Adafruit_SSD1306 &display) {
  if (!sm) return;
  uint32_t now = millis();

  // --- Periodic display update (every 500ms) ---
  static uint32_t last_display_update = 0;
  static int counter = 0;
  if (now - last_display_update > 500) {
    last_display_update = now;
    counter++;

    display.fillRect(0, 16, 128, 48, SSD1306_BLACK);
    display.setCursor(0, 16);
    display.printf("Cycles: %d\n", counter);
    display.printf("Heap: %d KB\n", ESP.getFreeHeap() / 1024);
    if (sm->status_msg[0] != '\0') {
      display.printf("%s\n", sm->status_msg);
    }
    display.display();
  }

  // --- State machine: runs non-blocking ---
  switch (sm->state) {
    case StateMachine::WAIT_NEXT_ACTION:
      if (now - sm->last_action_time >= sm->next_action_delay) {
        sm->target_dx = random(-250, 250);
        sm->target_dy = random(-250, 250);
        sm->current_dx = sm->target_dx;
        sm->current_dy = sm->target_dy;
        sm->state = StateMachine::MOVING_OUT;
        strcpy(sm->status_msg, "Moving out...");
        sm->last_step_time = now;
      }
      break;

    case StateMachine::MOVING_OUT: {
      if (now - sm->last_step_time >= random(25, 50)) {
        if (sm->current_dx == 0 && sm->current_dy == 0) {
          sm->state = StateMachine::MOVING_BACK;
          strcpy(sm->status_msg, "Returning...");
        } else {
          int ddx = sm->current_dx * (int)random(2, 16) / 100;
          int ddy = sm->current_dy * (int)random(2, 16) / 100;
          if (ddx == 0 && sm->current_dx != 0) ddx = (sm->current_dx > 0) ? 1 : -1;
          if (ddy == 0 && sm->current_dy != 0) ddy = (sm->current_dy > 0) ? 1 : -1;
          ddx = constrain(ddx, -127, 127);
          ddy = constrain(ddy, -127, 127);
          Mouse.move(ddx, ddy);
          sm->current_dx -= ddx;
          sm->current_dy -= ddy;
        }
        sm->last_step_time = now;
      }
      break;
    }

    case StateMachine::MOVING_BACK: {
      if (now - sm->last_step_time >= random(25, 50)) {
        if (sm->current_dx == -sm->target_dx && sm->current_dy == -sm->target_dy) {
          sm->state = StateMachine::WAIT_NEXT_ACTION;
          sm->last_action_time = now;
          sm->next_action_delay = random(3000, 7000);
          strcpy(sm->status_msg, "Waiting...");

          if (random(0, 3) == 0) {
            sm->state = StateMachine::TYPING;
            sm->typed_count = 0;
            sm->type_target = random(4, 16);
            strcpy(sm->status_msg, "Typing...");
          }
        } else {
          int ddx = (-sm->target_dx - sm->current_dx) * (int)random(2, 16) / 100;
          int ddy = (-sm->target_dy - sm->current_dy) * (int)random(2, 16) / 100;
          if (ddx == 0 && sm->current_dx != -sm->target_dx) ddx = (sm->current_dx < -sm->target_dx) ? 1 : -1;
          if (ddy == 0 && sm->current_dy != -sm->target_dy) ddy = (sm->current_dy < -sm->target_dy) ? 1 : -1;
          ddx = constrain(ddx, -127, 127);
          ddy = constrain(ddy, -127, 127);
          Mouse.move(ddx, ddy);
          sm->current_dx += ddx;
          sm->current_dy += ddy;
        }
        sm->last_step_time = now;
      }
      break;
    }

		case StateMachine::TYPING: {
		  // Pause has its own clock, separate from the per-keystroke gate
		  if (sm->typed_count == sm->type_target + 1) {
		    if (now - sm->pause_start >= 2000) {
		      sm->typed_count = -sm->type_target;      // negative = deleting
		      sm->last_step_time = now;
		      strcpy(sm->status_msg, "Deleting...");
		    }
		    break;
		  }
		
		  if (now - sm->last_step_time >= random(20, 90)) {
		    if (sm->typed_count < sm->type_target && sm->typed_count >= 0) {
		      char c = (random(0, 6) == 0) ? ' ' : (char)('a' + random(0, 26));
		      tapKey(c);
		      sm->typed_count++;
		    } else if (sm->typed_count == sm->type_target) {
		      sm->typed_count = sm->type_target + 1;   // enter pause
		      sm->pause_start = now;
		      strcpy(sm->status_msg, "Pausing...");
		    } else if (sm->typed_count < 0) {
		      tapKey(0xB2);                            // KEY_BACKSPACE
		      sm->typed_count++;
		      if (sm->typed_count == 0) {
		        sm->state = StateMachine::WAIT_NEXT_ACTION;
		        sm->last_action_time = now;
		        sm->next_action_delay = random(3000, 7000);
		        strcpy(sm->status_msg, "Waiting...");
		      }
		    }
		    sm->last_step_time = now;
		  }
		  break;
		}

    default:
      sm->state = StateMachine::WAIT_NEXT_ACTION;
      break;
  }
}

void end() {
  // Clean up - free state machine
  delete sm;
  sm = nullptr;
}

// Module instance
const Module fake_worker = {
  "Fake Worker",
  &worker,
  fake_worker::begin,
  fake_worker::tick,
  fake_worker::end
};

} // namespace fake_worker
