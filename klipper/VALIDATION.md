# Validation record

2026-12-01 development migration. No heating, homing, extrusion or printing was executed during automated checks.

## Device checks

JC8048W550 (5-inch, 16 MB flash, 8 MB PSRAM):

- `3.0-moonraker-dev4` flashed over USB and flash hash verified.
- Boot, GT911 touch sampling, saved four-target calibration and direct Wi-Fi/Moonraker connection verified. Dev4 showed startup reconnect attempts, then a connected steady-state reading; internal free heap measured about 35 KB.
- Invalid USB provisioning request rejected; existing connection remained online.
- Earlier build showed image drift and brightness cutoff near 70%, reported by the user.
- Dev3 uses 14 MHz panel clock, 150 Hz / 10-bit backlight PWM, deferred brightness persistence and DMA restart after calibration/settings writes. PWM initialization and connection succeeded; physical brightness and image-stability retest remains pending.
- Idle LCD scan measured about 32.6 Hz. Idle draw rate is not an animation benchmark. No new motion benchmark was run without the user present.

ESP32-8048S070C: earlier hub firmware was physically used. Direct Moonraker firmware has not yet been flashed to this board. Red colour accuracy remains unresolved from earlier tests.

No board in this new firmware family is currently certified **tested and working**. Compilation and prior desktop/hub testing do not establish that status.

## Automated checks

- Config import: exact object names, multiple files, duplicates, include warnings, comment filtering and non-English names.
- USB setup: firmware identity handshake, board mismatch protection, fragmented acknowledgement, explicit firmware rejection, no false success on a write without acknowledgement, port cleanup.
- Installer browser check: board catalog, unavailable-target warning and optional role-mapping controls render correctly.
- Printer read-only checks: Moonraker printer info, object list, object query and file list succeeded.

The local build logs record each board's compile result. Experimental targets still require physical display, touch, backlight and connection verification before their badge can change.

## Display implementation notes

Brightness was previously persisted on every slider change. Writes now wait until the finger is released and the value has been stable for 1.5 seconds. Espressif documents shared flash/PSRAM bandwidth and cache restrictions as causes of RGB display drift: https://docs.espressif.com/projects/esp-faq/en/latest/software-framework/peripherals/lcd.html#why-do-i-get-drift-overall-drift-of-the-display-when-esp32-s3-is-driving-an-rgb-lcd-screen

The 150 Hz backlight setting was rejected at 8-bit resolution on this device. At 10-bit resolution it initializes successfully. Physical brightness response still requires the pending user test; successful PWM setup alone is not proof of a fix.

Dev4 also reduces the small panel's LVGL partial draw buffer to ten lines to leave more internal RAM for Wi-Fi. Its twenty-line DMA bounce buffers remain unchanged. Waveshare CH422G profiles provide on/off backlight control, not proportional PWM dimming. The MaTouch UHD profile scales partial UI updates into the native framebuffer; its frame rate has not been measured on hardware.

All eight RGB targets compiled successfully as `3.0-moonraker-dev4`. Factory image size and boot-header flash capacity were checked (8 MB Waveshare; 16 MB other targets), and SHA-256 sums were generated alongside the installer artifacts.
