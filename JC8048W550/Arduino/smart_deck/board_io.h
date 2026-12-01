#pragma once
#include "config.h"
#include <SPI.h>
#include <Wire.h>
#ifdef SMARTDECK_MATOUCH
#include <SD_MMC.h>
static auto &deckStorage = SD_MMC;
static bool mountDeckStorage() {
  return SD_MMC.setPins(12, 11, 13) && SD_MMC.begin("/sdcard", true, false);
}
#else
#include <SD.h>
static auto &deckStorage = SD;
#ifdef SMARTDECK_WAVE
// EXIO1 touch reset, EXIO2 backlight, EXIO3 display reset, EXIO4 card select.
// EXIO5 stays low for USB. The SD card is the only device on this SPI bus.
static uint8_t waveOutputs = 0;
static void waveWrite(uint8_t address, uint8_t value) {
  Wire.beginTransmission(address);
  Wire.write(value);
  Wire.endTransmission();
}
static void waveBacklight(bool enabled) {
  bitWrite(waveOutputs, 2, enabled);
  waveWrite(0x38, waveOutputs);
}
static void initWavePanel() {
  Wire.begin(8, 9);
  pinMode(4, OUTPUT);
  digitalWrite(4, LOW);
  waveWrite(0x38, 0);
  waveWrite(0x24, 1);
  delay(100);
  waveOutputs = bit(1) | bit(2) | bit(3);
  waveWrite(0x38, waveOutputs);
  delay(200);
  pinMode(4, INPUT);
}
#endif
static bool mountDeckStorage() {
#ifdef SMARTDECK_WAVE
  SPI.setHwCs(false);
  SPI.begin(12, 13, 11, -1);
#endif
  return SD.begin(SD_CS);
}
#endif
