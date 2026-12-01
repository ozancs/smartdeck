#pragma once
#include "selected_board.h"
#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 480
#ifdef DECK_UHD
#define PANEL_WIDTH 1024
#define PANEL_HEIGHT 600
#else
#define PANEL_WIDTH SCREEN_WIDTH
#define PANEL_HEIGHT SCREEN_HEIGHT
#endif
#define TOUCH_WIDTH SCREEN_WIDTH
#define TOUCH_HEIGHT SCREEN_HEIGHT
#ifdef DECK_WAVE
#define TOUCH_SDA 8
#define TOUCH_SCL 9
#define TOUCH_INT -1
#define TOUCH_RST -1
#define GFX_BL -1
#elif defined(DECK_MATOUCH)
#define TOUCH_SDA 17
#define TOUCH_SCL 18
#define TOUCH_INT -1
#define TOUCH_RST 38
#define GFX_BL 10
#else
#define TOUCH_SDA 19
#define TOUCH_SCL 20
#define TOUCH_INT 0
#define TOUCH_RST 38
#define GFX_BL 2
#endif
#define TOUCH_ROTATION ROTATION_INVERTED
#if defined(EKRAN_5INCH) || defined(DECK_GUITION)
#define BL_PWM_FREQ 150
#else
#define BL_PWM_FREQ 1500
#endif
#define BL_PWM_RESOLUTION 10
