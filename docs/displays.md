# Display reference

Match the model, PCB revision and touch controller before selecting firmware. The Windows app currently includes the 5-inch JC8048W550 image. The other entries in the firmware menu identify boards for porting.

| Board | Display and touch | Manufacturer documents |
| --- | --- | --- |
| JC8048W550 | 800 × 480 RGB, GT911 capacitive variant | [Pin assignments and device configuration](https://github.com/Guition-JC/Guition/tree/3dd044478e934a574df4e44d9cf5fde19171d0f8/components/board/guition_boards/jc8048w550) |
| ESP32-8048S043 | 800 × 480 RGB, GT911 capacitive variant | [Pin assignments and device configuration](https://github.com/Guition-JC/Guition/tree/3dd044478e934a574df4e44d9cf5fde19171d0f8/components/board/guition_boards/esp32_8048s043) |
| ESP32-8048S050 | 800 × 480 RGB, GT911 capacitive variant | [Pin assignments and device configuration](https://github.com/Guition-JC/Guition/tree/3dd044478e934a574df4e44d9cf5fde19171d0f8/components/board/guition_boards/esp32_8048s050) |
| ESP32-8048S070 | 800 × 480 RGB, GT911 capacitive variant | [Pin assignments and device configuration](https://github.com/Guition-JC/Guition/tree/3dd044478e934a574df4e44d9cf5fde19171d0f8/components/board/guition_boards/esp32_8048s070) |
| ESP32-3248S035 | 320 × 480 ST7796, capacitive or resistive | [Pin assignments and device configuration](https://github.com/Guition-JC/Guition/tree/3dd044478e934a574df4e44d9cf5fde19171d0f8/components/board/guition_boards/esp32_3248s035) |
| ESP32-2432S028 | 240 × 320 SPI, XPT2046 on R variant. Check panel revision | [Pin assignments and device configuration](https://github.com/Guition-JC/Guition/tree/3dd044478e934a574df4e44d9cf5fde19171d0f8/components/board/guition_boards/esp32_2432s028) |
| Waveshare ESP32-S3-Touch-LCD-4.3 | 4.3-inch touch display | [Schematic and datasheets](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3/Resources-And-Documents) |
| Waveshare ESP32-S3-Touch-LCD-7 | 7-inch touch display | [Schematic and datasheets](https://docs.waveshare.com/ESP32-S3-Touch-LCD-7/Resources-And-Documents) |

## ESP32-2432S028R wiring

| Peripheral | GPIO |
| --- | --- |
| TFT | MISO 12, MOSI 13, clock 14, CS 15, DC 2, backlight 21. Reset unconnected. |
| XPT2046 | IRQ 36, MOSI 32, MISO 39, clock 25, CS 33 |
| microSD | MISO 19, MOSI 23, clock 18, CS 5 |
| Active-low RGB LED | Red 4, green 16, blue 17 |
| Light sensor and speaker | ADC input 34, amplifier input 26 |
| Controls and serial | BOOT 0, dedicated reset, UART TX 1 and RX 3 |
| Expansion | P3 exposes 35 (input only), 22 and the shared backlight 21. CN1 exposes 22 and 27. Suggested encoder I²C is SDA 27, SCL 22. |

[Community pin report](https://github.com/ozancs/smartdeck/issues/8) · [Guition board catalog](https://components.espressif.com/components/guition-jc/guition_boards)

