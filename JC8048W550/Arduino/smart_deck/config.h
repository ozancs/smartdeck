/*******************************************************************************
 * config.h - SmartDeck Hardware Configuration
 * 
 * Pin definitions, display selection and layout constants.
 * Grid layout is auto-calculated based on SCREEN_INCH.
 ******************************************************************************/

#ifndef CONFIG_H
#define CONFIG_H

//=============================================================================
// DEVICE INFO
//=============================================================================
#define DEVICE_NAME   "Smart Deck"

//=============================================================================
// DISPLAY SELECTION (uncomment ONE)
//=============================================================================
#if defined(SMARTDECK_CYD_ILI9341)
  #define ESP32_CYD_ILI9341
  #define SCREEN_INCH 3
  #define SCREEN_WIDTH 320
  #define SCREEN_HEIGHT 240
  #define SCREEN_ROTATION 1
#elif defined(SMARTDECK_35C)
  #define ESP32_3248S035
  #define SCREEN_INCH 3
  #define SCREEN_WIDTH 480
  #define SCREEN_HEIGHT 320
  #define SCREEN_ROTATION 1
#elif defined(SMARTDECK_MATOUCH_HD) || defined(SMARTDECK_MATOUCH_UHD)
  #define SMARTDECK_MATOUCH
  #define SCREEN_INCH 7
  #ifdef SMARTDECK_MATOUCH_UHD
    #define SCREEN_WIDTH 1024
    #define SCREEN_HEIGHT 600
  #else
    #define SCREEN_WIDTH 800
    #define SCREEN_HEIGHT 480
  #endif
  #define SCREEN_ROTATION 0
#elif defined(SMARTDECK_WAVE43) || defined(SMARTDECK_WAVE7)
  #define SMARTDECK_WAVE
  #ifdef SMARTDECK_WAVE7
    #define SCREEN_INCH 7
  #else
    #define SCREEN_INCH 5
  #endif
  #define SCREEN_WIDTH 800
  #define SCREEN_HEIGHT 480
  #define SCREEN_ROTATION 0
#elif defined(SMARTDECK_43C) || defined(SMARTDECK_50C)
  #define SMARTDECK_GUITION_RGB
  #define SCREEN_INCH 5
  #define SCREEN_WIDTH 800
  #define SCREEN_HEIGHT 480
  #define SCREEN_ROTATION 0
#elif defined(SMARTDECK_70C)
  #define ESP32_8048S070
  #define SCREEN_INCH 7
  #define SCREEN_WIDTH 800
  #define SCREEN_HEIGHT 480
  #define SCREEN_ROTATION 0
#else
  #define ESP32_JC8048W550
  #define SCREEN_INCH 5
  #define SCREEN_WIDTH 800
  #define SCREEN_HEIGHT 480
  #define SCREEN_ROTATION 0
#endif

// GRID LAYOUT (Auto-calculated based on SCREEN_INCH)
//=============================================================================
#if defined(ESP32_CYD_ILI9341)
  #define CELL_W 64
  #define CELL_H 64
  #define CELL_PADDING 6
  #define CORNER_RADIUS 12
  #define TITLE_BOX_HEIGHT 14
  #define TITLE_BOX_MARGIN_Y 2
  #define STROKE_WIDTH 2
#elif SCREEN_INCH == 3
  #define CELL_W              80
  #define CELL_H              80
  #define CELL_PADDING        10
  #define CORNER_RADIUS       20
  #define TITLE_BOX_HEIGHT    15
  #define TITLE_BOX_MARGIN_Y  2
  #define STROKE_WIDTH        2
#elif SCREEN_INCH == 5
  #define CELL_W              110
  #define CELL_H              110
  #define CELL_PADDING        17
  #define CORNER_RADIUS       20
  #define TITLE_BOX_HEIGHT    35
  #define TITLE_BOX_MARGIN_Y  3
  #define STROKE_WIDTH        2
#elif SCREEN_INCH == 7
  #define CELL_W              90
  #define CELL_H              90
  #define CELL_PADDING        17
  #define CORNER_RADIUS       15
  #define TITLE_BOX_HEIGHT    35
  #define TITLE_BOX_MARGIN_Y  3
  #define STROKE_WIDTH        2
#else
  #error "Invalid SCREEN_INCH! Use 3, 5, or 7"
#endif

//=============================================================================
// TOUCH PANEL PINS (GT911)
//=============================================================================
#if defined(SMARTDECK_MATOUCH)
  #define TOUCH_SDA 17
  #define TOUCH_SCL 18
  #define TOUCH_INT -1
  #define TOUCH_RST 38
  #define TOUCH_WIDTH SCREEN_WIDTH
  #define TOUCH_HEIGHT SCREEN_HEIGHT
  #define TOUCH_ROTATION ROTATION_NORMAL
  #define LED_PIN -1
#elif defined(SMARTDECK_WAVE)
  #define TOUCH_SDA 8
  #define TOUCH_SCL 9
  #define TOUCH_INT -1
  #define TOUCH_RST -1
  #define TOUCH_WIDTH SCREEN_WIDTH
  #define TOUCH_HEIGHT SCREEN_HEIGHT
  #define TOUCH_ROTATION ROTATION_INVERTED
  #define SD_CS -1
  #define LED_PIN -1
#elif defined(ESP32_CYD_ILI9341)
  #define SD_CS 5
  #define LED_PIN -1
#elif defined(ESP32_3248S035)
  #define TOUCH_SDA 33
  #define TOUCH_SCL 32
  #define TOUCH_INT 21
  #define TOUCH_RST 25
  #define TOUCH_WIDTH 320
  #define TOUCH_HEIGHT 480
  #define TOUCH_ROTATION ROTATION_INVERTED
  #define SD_CS 5
  #define LED_PIN -1
#else
  #define TOUCH_SDA 19
  #define TOUCH_SCL 20
  #define TOUCH_INT 0
  #define TOUCH_RST 38
  #define TOUCH_WIDTH SCREEN_WIDTH
  #define TOUCH_HEIGHT SCREEN_HEIGHT
  #define TOUCH_ROTATION ROTATION_INVERTED
  #define SD_CS 10
  #if defined(SMARTDECK_GUITION_RGB) || defined(ESP32_8048S070)
    #define LED_PIN -1
  #else
    #define LED_PIN 18
  #endif
#endif
#define LED_COUNT         16
#define LED_OFFSET        0   // LED ring rotation offset in degrees (0-359)

//=============================================================================
// ROTARY ENCODER (AS5600)
//=============================================================================
// The encoder shares the GT911 bus on capacitive models.
#define KNOB_THRESHOLD    25

//=============================================================================
// BACKLIGHT PWM
//=============================================================================
#define BL_PWM_CHANNEL    0
#define BL_PWM_FREQ       1500
#define BL_PWM_RESOLUTION 8

//=============================================================================
// COMMUNICATION
// 0: Direct USB Serial to PC
// 1: ESP-NOW to dongle
//=============================================================================
#define DONGLE_MODE       0
#define RECEIVER_MAC      { 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF }

#endif // CONFIG_H