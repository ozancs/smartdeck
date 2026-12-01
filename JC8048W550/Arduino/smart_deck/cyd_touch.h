#pragma once
#include <Arduino.h>

// The XPT2046 has separate signal pins from both hardware SPI devices.
class CydTouch {
  static constexpr int cs = 33, irq = 36, clk = 25, mosi = 32, miso = 39;
  uint16_t sample(uint8_t command) {
    digitalWrite(cs, LOW);
    shiftOut(mosi, clk, MSBFIRST, command);
    delayMicroseconds(5);
    uint16_t value = uint16_t(shiftIn(miso, clk, MSBFIRST)) << 8;
    value |= shiftIn(miso, clk, MSBFIRST);
    digitalWrite(cs, HIGH);
    return (value >> 3) & 0xfff;
  }
public:
  struct Point { int x, y; } points[1] = {};
  bool isTouched = false;
  void begin() {
    pinMode(irq, INPUT);
    pinMode(miso, INPUT);
    pinMode(mosi, OUTPUT);
    pinMode(clk, OUTPUT);
    digitalWrite(clk, LOW);
    pinMode(cs, OUTPUT);
    digitalWrite(cs, HIGH);
    sample(0x90);
  }
  void read() {
    isTouched = digitalRead(irq) == LOW;
    if (!isTouched) return;
    const int x = sample(0xd0);
    const int y = sample(0x90);
    isTouched = digitalRead(irq) == LOW;
    if (isTouched) {
      points[0].x = constrain(map(x, 250, 3800, 0, SCREEN_WIDTH-1), 0, SCREEN_WIDTH-1);
      points[0].y = constrain(map(y, 300, 3800, 0, SCREEN_HEIGHT-1), 0, SCREEN_HEIGHT-1);
    }
  }
};
