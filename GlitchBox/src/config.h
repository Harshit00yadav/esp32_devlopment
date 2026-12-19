#ifndef CONFIG_H
#define CONFIG_H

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

// ---------[ESP32S3 BOOT BUTTON]---------
#define BACK_PIN 0

//---------[ MODULE INDEX INDICATOR]------
#define MII_RADIUS          2
#define MII_HILIGHT_RADIUS  (MII_RADIUS + 3)
#define MII_SEPERATION      (MII_HILIGHT_RADIUS * 3)
#define MII_START_X         (MII_HILIGHT_RADIUS + 2)
#define MII_START_Y         (SCREEN_H - (MII_HILIGHT_RADIUS + 2))

#endif
