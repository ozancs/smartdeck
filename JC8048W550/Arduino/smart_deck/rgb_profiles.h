#pragma once
#define GFX_DEV_DEVICE 1
#define RGB_PANEL
#if defined(SMARTDECK_WAVE)
Arduino_ESP32RGBPanel *rgbpanel = new Arduino_ESP32RGBPanel(
    5, 3, 46, 7, 1, 2, 42, 41, 40, 39, 0, 45, 48, 47, 21, 14, 38, 18, 17, 10,
    0, 8, 4, 8, 0, 8, 4, 8, 1, 16000000);
#else
#ifdef SMARTDECK_MATOUCH
#define GFX_BL 10
#else
#define GFX_BL 2
#endif
Arduino_ESP32RGBPanel *rgbpanel = new Arduino_ESP32RGBPanel(
    40, 41, 39, 42, 45, 48, 47, 21, 14, 5, 6, 7, 15, 16, 4, 8, 3, 46, 9, 1,
#if defined(SMARTDECK_MATOUCH_UHD)
    1, 40, 48, 128, 1, 13, 3, 45, 1, 16000000);
#elif defined(SMARTDECK_MATOUCH_HD)
    0, 210, 30, 16, 0, 22, 13, 10, 1, 16000000);
#else
    0, 8, 4, 8, 0, 8, 4, 8, 0, 16000000);
#endif
#endif
Arduino_RGB_Display *gfx = new Arduino_RGB_Display(SCREEN_WIDTH, SCREEN_HEIGHT, rgbpanel, SCREEN_ROTATION, true);
