# Display reference

Match the model, PCB revision and touch controller before selecting firmware. The Windows CI build compiles each target from source and embeds the four flash segments for each board. JC8048W550 is the original device. The other targets are experimental and need testing on the matching PCB revision.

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
| Makerfabs MaTouch 7-inch HD and UHD | 800 × 480 or 1024 × 600, GT911 | [Manufacturer documentation](https://wiki.makerfabs.com/MaTouch_ESP32_S3_7_Paralle_%20TFT_with_Touch.html) |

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


## Build an image

Install Arduino CLI and the Espressif ESP32 core 2.0.17. Run the build from the repository root. The script uses the bundled libraries and adds the board to the installer menu after compilation. Pass `--output <directory>` to inspect the four images separately.

```sh
python tools/build_firmware.py JC8048W550
python tools/build_firmware.py ESP32-8048S070C
python tools/build_firmware.py ESP32-3248S035C
python tools/build_firmware.py ESP32-2432S028R-ILI9341
```

The CYD target is for the original ILI9341 resistive variant. ST7789 revisions need their own panel initialization. The new targets require hardware checks for display orientation, touch mapping, SD access and USB reconnection.

The build also accepts ESP32-8048S043C, ESP32-8048S050C, MaTouch7-800x480, MaTouch7-1024x600, Waveshare ESP32-S3-Touch-LCD-4.3 and Waveshare ESP32-S3-Touch-LCD-7. Quote names containing a space. Waveshare targets are the original 800 × 480 CH422G models. Their backlight supports on/off. MaTouch uses one-bit SDMMC on CLK 12, CMD 11 and D0 13. The Guition S043C/S050C targets use the manufacturer's DE 40, VSYNC 41 RGB pinout. Select only the matching wiring revision.
