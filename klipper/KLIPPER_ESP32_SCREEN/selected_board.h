#pragma once
#if defined(DECK_PROFILE_5INCH)
#define EKRAN_5INCH 1
#define DECK_BOARD_ID "JC8048W550"
#elif defined(DECK_PROFILE_43C)
#define DECK_GUITION 1
#define DECK_BOARD_ID "ESP32-8048S043C"
#elif defined(DECK_PROFILE_50C)
#define DECK_GUITION 1
#define DECK_BOARD_ID "ESP32-8048S050C"
#elif defined(DECK_PROFILE_WAVE43)
#define DECK_WAVE 1
#define DECK_BOARD_ID "Waveshare ESP32-S3-Touch-LCD-4.3"
#elif defined(DECK_PROFILE_WAVE7)
#define DECK_WAVE 1
#define DECK_BOARD_ID "Waveshare ESP32-S3-Touch-LCD-7"
#elif defined(DECK_PROFILE_MATOUCH_UHD)
#define DECK_MATOUCH 1
#define DECK_UHD 1
#define DECK_BOARD_ID "MaTouch7-1024x600"
#elif defined(DECK_PROFILE_MATOUCH)
#define DECK_MATOUCH 1
#define DECK_BOARD_ID "MaTouch7-800x480"
#else
#define EKRAN_7INCH 1
#define DECK_BOARD_ID "ESP32-8048S070C"
#endif
