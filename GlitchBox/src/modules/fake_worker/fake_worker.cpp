#include "fake_worker.h"
#include "USB.h"
#include "USBHIDMouse.h"
#include "USBHIDKeyboard.h"

namespace fake_worker {

USBHIDMouse Mouse;
USBHIDKeyboard Keyboard;

bool usb_initialized = false;

static constexpr uint8_t KEY_BACKSPACE_CODE = 0xB2;
static constexpr int MAX_TABS = 4;

// State machine - allocated in begin(), freed in end()
struct StateMachine {
  enum State {
    IDLE,
    WAIT_NEXT_ACTION,
    MOVING_OUT,
    MOVING_BACK,
    TYPING,
		SWITCHING
  } state = IDLE;

  uint32_t last_action_time = 0;
  uint32_t next_action_delay = 0;
  int target_dx = 0, target_dy = 0;
  int current_dx = 0, current_dy = 0;
  int typed_count = 0;
  int type_target = 0;
  uint32_t last_step_time = 0;
  uint32_t step_interval = 0;     // rolled ONCE each time last_step_time is set
  uint32_t pause_start = 0;

  // Non-blocking key tap: pressed on one tick, released on a later one
  uint8_t  key_down = 0;          // 0 = nothing held
  uint32_t key_release_at = 0;

	// Alt+Tab bookkeeping
	bool away = false;
	bool alt_held = false;
	bool type_after = false;
	int  tabs_left = 0;
	int  tabs_sent = 0;

  // Display bookkeeping
  uint32_t last_display_check = 0;
  uint32_t cycles = 0;            // completed move/type cycles
  uint16_t last_heap_kb = 0xFFFF;
  bool     dirty = true;
  char status_msg[32] = "";
} *sm = nullptr;

static void set_status(const char *msg) {
  strcpy(sm->status_msg, msg);
  sm->dirty = true;
}

// Stamp the step clock and roll the next interval a single time
static void arm_step(uint32_t now, uint32_t lo, uint32_t hi) {
  sm->last_step_time = now;
  sm->step_interval = random(lo, hi);
}

static void schedule_next_action(uint32_t now) {
  sm->state = StateMachine::WAIT_NEXT_ACTION;
  sm->last_action_time = now;
  sm->next_action_delay = random(3000, 7000);
}

static void press_key(uint8_t key, uint32_t now) {
  Keyboard.press(key);
  sm->key_down = key;
  sm->key_release_at = now + random(20, 90);
}

static void start_typing() {
  sm->state = StateMachine::TYPING;
  sm->typed_count = 0;
  sm->type_target = random(4, 16);
  set_status("Typing...");
}

// Away: go back with one Alt+Tab. At home: leave with 1..MAX_TABS Tabs.
static void start_switch(uint32_t now, bool type_after) {
  sm->tabs_left = sm->away ? 1 : random(1, MAX_TABS + 1);
  sm->tabs_sent = 0;
  sm->type_after = type_after;
  Keyboard.press(KEY_LEFT_ALT);
  sm->alt_held = true;
  sm->state = StateMachine::SWITCHING;
  set_status(sm->away ? "Tab: returning" : "Tab: leaving");
  arm_step(now, 60, 150);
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

  uint32_t now = millis();

  if (!usb_initialized) {
    Mouse.begin();
    Keyboard.begin();
    USB.begin();
    randomSeed(esp_random());
    usb_initialized = true;

  }
	schedule_next_action(now);
	set_status("Starting...");
}

void tick(Adafruit_SSD1306 &display, int delta, bool enter) {
  if (!sm) return;
  uint32_t now = millis();

  // --- Release a held key once its hold time is up ---
  if (sm->key_down && (int32_t)(now - sm->key_release_at) >= 0) {
    Keyboard.release(sm->key_down);
    sm->key_down = 0;
  }

  // --- Display: poll every 500ms, redraw only if something changed ---
  if (now - sm->last_display_check > 500) {
    sm->last_display_check = now;

    uint16_t heap_kb = ESP.getFreeHeap() / 1024;
    if (heap_kb != sm->last_heap_kb) {
      sm->last_heap_kb = heap_kb;
      sm->dirty = true;
    }

    if (sm->dirty) {
      sm->dirty = false;
      display.fillRect(0, 16, 128, 48, SSD1306_BLACK);
      display.setCursor(0, 16);
      display.printf("Cycles: %u\n", (unsigned)sm->cycles);
      display.printf("Heap: %u KB\n", (unsigned)heap_kb);
      if (sm->status_msg[0] != '\0') {
        display.printf("%s\n", sm->status_msg);
      }
      display.display();
    }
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
        set_status("Moving out...");
        arm_step(now, 25, 50);
      }
      break;

    case StateMachine::MOVING_OUT: {
      if (now - sm->last_step_time >= sm->step_interval) {
        if (sm->current_dx == 0 && sm->current_dy == 0) {
          sm->state = StateMachine::MOVING_BACK;
          set_status("Returning...");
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
        arm_step(now, 25, 50);
      }
      break;
    }

    case StateMachine::MOVING_BACK: {
      if (now - sm->last_step_time >= sm->step_interval) {
        if (sm->current_dx == -sm->target_dx && sm->current_dy == -sm->target_dy) {
          sm->cycles++;
          schedule_next_action(now);
          set_status("Waiting...");
					int roll = random(0, 100);
          if (roll < 33) {
            if (sm->away) start_switch(now, true);
            else start_typing();
          } else if (roll < 55) {
            start_switch(now, false);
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
        arm_step(now, 25, 50);
      }
      break;
    }

    case StateMachine::TYPING: {
      // Pause has its own clock, separate from the per-keystroke gate
      if (sm->typed_count == sm->type_target + 1) {
        if (now - sm->pause_start >= 2000) {
          sm->typed_count = -sm->type_target;      // negative = deleting
          arm_step(now, 40, 180);
          set_status("Deleting...");
        }
        break;
      }

      // Wait for the previous key to be released before the next press
      if (sm->key_down) break;

      if (now - sm->last_step_time >= sm->step_interval) {
        if (sm->typed_count < sm->type_target && sm->typed_count >= 0) {
          char c = (random(0, 6) == 0) ? ' ' : (char)('a' + random(0, 26));
          press_key(c, now);
          sm->typed_count++;
        } else if (sm->typed_count == sm->type_target) {
          sm->typed_count = sm->type_target + 1;   // enter pause
          sm->pause_start = now;
          set_status("Pausing...");
        } else if (sm->typed_count < 0) {
          press_key(KEY_BACKSPACE_CODE, now);
          sm->typed_count++;
          if (sm->typed_count == 0) {
            schedule_next_action(now);
            set_status("Waiting...");
          }
        }
        arm_step(now, 40, 180);
      }
      break;
    }

		case StateMachine::SWITCHING: {
      if (sm->key_down || now - sm->last_step_time < sm->step_interval) break;

      if (sm->alt_held) {
        if (sm->tabs_left > 0) {
          press_key(KEY_TAB, now);
          sm->tabs_left--;
          sm->tabs_sent++;
          arm_step(now, 120, 300);
        } else {
          Keyboard.release(KEY_LEFT_ALT);
          sm->alt_held = false;
          sm->away = !sm->away;
          arm_step(now, 600, 1200);
        }
      } else if (sm->type_after) {
        start_typing();
      } else {
        schedule_next_action(now);
        set_status("Waiting...");
      }
      break;
    }

    default:
      schedule_next_action(now);
      break;
  }
}

void end() {
	if (!sm) return;
  if (sm->alt_held && sm->tabs_sent > 0) sm->away = !sm->away;
  Keyboard.releaseAll();
  if (sm->away) {
    delay(300);
    Keyboard.press(KEY_LEFT_ALT);
    delay(80);
    Keyboard.press(KEY_TAB);
    delay(80);
    Keyboard.releaseAll();
  }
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
