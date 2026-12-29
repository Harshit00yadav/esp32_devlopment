#pragma once
#include <Adafruit_SSD1306.h>
#include <stddef.h>

namespace rotaryEncoderKeyboard {

inline constexpr size_t PASSWORD_MAX_LENGTH = 64;
inline constexpr char keychars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ~!@#$%^&*()_+`-=[]{}?/,.<>|\\0123456789";
inline constexpr size_t keychars_len = sizeof(keychars) - 1;

enum SpecialIndex : int {
	IDX_CONFIRM   = 0,
	IDX_BACKSPACE = 1,
	SPECIAL_COUNT = 2
};
inline constexpr size_t total_len = keychars_len + SPECIAL_COUNT;

inline int chIndx = 0;
inline char outStr[PASSWORD_MAX_LENGTH] = {0};
inline size_t outIndx = 0;

inline char* getStrInput(const char* header, Adafruit_SSD1306 &display, int delta, bool enter) {
	if (total_len > 0 && delta != 0) {
		chIndx = ((chIndx + delta) % (int)total_len + (int)total_len) % (int)total_len;
	}

	bool isBackspace = (chIndx == IDX_BACKSPACE);
	bool isConfirm   = (chIndx == IDX_CONFIRM);
	char currentChar = (isBackspace || isConfirm) ? '\0' : keychars[chIndx - SPECIAL_COUNT];

	char* result = NULL;

	if (enter) {
		if (isConfirm) {
			outStr[outIndx] = '\0';
			result = outStr;
			outIndx = 0;
			chIndx = 0;
		} else if (isBackspace) {
			if (outIndx > 0) {
				outIndx--;
				outStr[outIndx] = '\0';
			}
		} else if (outIndx < PASSWORD_MAX_LENGTH - 1) {
			outStr[outIndx++] = currentChar;
			outStr[outIndx] = '\0';
		}
	}

	// ---- draw ----
	display.clearDisplay();
	display.setTextSize(1);
	display.setTextColor(SSD1306_WHITE, SSD1306_BLACK);
	display.setCursor(0, 0);
	if (header) display.println(header);

	display.setCursor(0, 16);
	display.print(outStr);
	display.setTextColor(SSD1306_BLACK, SSD1306_WHITE);
	display.print(" ");
	display.setTextColor(SSD1306_WHITE, SSD1306_BLACK);

	display.setCursor(0, 40);
	if (isBackspace) {
		display.print(" <DEL ");
	} else if (isConfirm) {
		display.print(" OK ");
	} else {
		display.print(" ");
		display.print(currentChar);
		display.print(" ");
	}
	display.drawRect(0, 38, 34, 11, SSD1306_WHITE);
	display.display();
	return result;
}
}
