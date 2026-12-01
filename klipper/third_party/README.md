# RGB44 source attribution

`KLIPPER_ESP32_SCREEN/rgb44.c` and `rgb44.h` derive from umeiko/KlipperScreen-esp, commit `acad295d4081eba0b671e4c8dce770a0d0efc4b0`, under the MIT license in `rgb44-LICENSE.txt`.

Source: https://github.com/umeiko/KlipperScreen-esp/tree/acad295d4081eba0b671e4c8dce770a0d0efc4b0/src/bsp/esp32

Local adaptations select only JC8048W550 and use the GDMA link-alignment and final-node API supplied by Arduino ESP32 3.3.2. The SmartDeck adapter preserves the existing pinout and 16 MHz timings, flushes the PSRAM cache before swapping, waits for the actual swap, and starts rendering into the inactive framebuffer. Other board profiles retain the standard ESP-IDF RGB driver.
