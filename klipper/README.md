# SmartDeck Klipper — direct Moonraker edition

Development work, separate from the existing desktop macro-deck firmware.

- Wi-Fi STA + Moonraker HTTP API; no ESP-NOW or hub needed.
- Network I/O runs on a background task; LVGL and touch remain responsive during HTTP waits.
- Discovery reads actual Klipper object and macro names. Optional USB setup maps the chamber heater, auxiliary fan and light explicitly.
- Files appear newest first, five per page (up to 200); labels use ellipsis while commands preserve full paths up to 511 bytes.
- Macros open on favourites. Movement/preset/macro confirmation dialogs remain enabled.
- Extrude/retract amounts: 1, 5, 10, 25, 50, 100 mm. Klipper's temperature and distance limits remain authoritative.
- First boot calibrates touch with three samples and a fourth verification point. Settings → Touch repeats calibration.

## Build

Use a separate Arduino configuration with ESP32 core **3.3.2**, LVGL **9.5.0**, ArduinoJson **7.4.2** and TAMC_GT911. The desktop product continues using its own toolchain.

```sh
python tools/build_klipper.py JC8048W550 --output klipper/installer/firmware/JC8048W550
python tools/build_klipper.py ESP32-8048S070C --output klipper/installer/firmware/ESP32-8048S070C
node --test klipper/tests/*.test.mjs
```

Use `--arduino-cli` and `--config-file` for an isolated installation. Waveshare profiles use 8 MB flash; the other current build targets use 16 MB flash. All require octal PSRAM. Do not flash a 16 MB image onto an 8 MB revision. The board label alone does not establish flash capacity.

## USB setup and Pages

Serve `installer/` from localhost or HTTPS. Run the **Build Klipper installer** workflow to compile the images and produce a Pages artifact. Publishing is an explicit workflow input; configure repository Pages to use GitHub Actions first. Deploying to repository Pages replaces the existing root Pages site, if any.

Select the exact board, install, then release the flasher connection and save network settings over USB. The firmware acknowledges saved settings; that acknowledgement does not imply Wi-Fi or Moonraker has connected. Check the display for connection state. API keys and Wi-Fi passwords stay in browser memory and device NVS; they are not sent to the hosting server. No settings are stored in URLs or browser storage.

`printer.cfg` import reads only section names in the supplied files, locally. Supply included files too; include paths and wildcard expansion are not resolved. A printer config usually does not contain the Wi-Fi password or Moonraker address. Those must be entered separately. Role overrides are applied only if the matching object is discovered on the printer.

## Validation status and limits

The installer lists the ten SmartDeck hardware options. Eight RGB boards have build targets, including Guition, Sunton, Waveshare CH422G revisions and MaTouch HD. MaTouch UHD scales the logical 800×480 UI to native 1024×600 output. The two classic ESP32 SPI boards remain unavailable until their layout and driver ports are complete; a desktop profile is not a tested Klipper driver. Neither new Moonraker target is labelled **tested and working** until device-level validation is recorded.

Prior hardware observations: 7-inch hub firmware worked, with red colour accuracy unresolved; 5-inch RGB sync polarity was corrected but physical image stability still needs confirmation. These do not certify this release.

HTTP status polling runs every 500 ms. A command timeout is reported as an unknown result and is never automatically retried. Deep sleep is disabled while RGB DMA runs. Queue management, Spoolman and hub node controls are not enabled in this edition. Basic printing, temperature controls, jogging, macros and file metadata use Moonraker directly. No real motion, heating or printing is part of automated validation.

Old firmware and its NVS namespace are preserved during an application-only development flash. The new namespace is `moon_deck`; existing local Wi-Fi and UI preferences (including Z direction and favourites) migrate once from `klvcfg`. Factory merged images erase saved settings; back up before changing firmware families.
