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

The early dev4 observations above are historical. Subsequent dev7/dev8 results below establish tested-and-working status for JC8048W550 display, touch, brightness and Moonraker connection only. Other boards and printer actions remain unvalidated.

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

## Dev5 panel-clock correction

The user reported full-screen colour cycling, followed by a white screen on dev4. Stopping the software benchmark, selecting Home and restarting RGB DMA did not restore the physical image, although serial logs reported normal UI rendering. Dev5 restores the JC8048W550 pixel clock from 14 MHz to its prior 16 MHz; brightness PWM and the draw buffers are unchanged. Physical recovery and brightness response still require verification.

This same low-clock colour-cycle symptom is documented in another implementation's hardware investigation: https://umeiko.github.io/KlipperScreen-esp/jc8048w550-rgb-display-guide/. It supports the clock hypothesis but does not prove this device is fixed.

User feedback after dev5: Home returned, but image breaking/glitches remain. Serial steady state confirmed Moonraker connected and about 37.2 completed frames per second while idle.

Dev6 tests LVGL DIRECT double-buffer rendering on JC8048W550 while retaining 16 MHz and the twenty-line bounce buffers. Serial `render-partial` and `render-direct` allow a reversible comparison. Other boards keep partial rendering. Physical stability is not yet verified.

User feedback after dev6: breaking began on page changes. The running device was switched back to PARTIAL; DIRECT with the stock bounce-buffer driver is not a validated fix.

Dev7 replaces only the JC8048W550 transport with the MIT-licensed RGB44 one-shot DMA driver (attribution in `third_party/README.md`), preserves the dev5 16 MHz pin/timing settings, writes back framebuffer cache before presentation, and waits for the actual VSYNC swap. It reports DMA-late counts. It requires new physical validation; other boards still use the standard ESP-IDF driver.

Dev7 small-board build and app-only flash succeeded, with flash hash verified. Serial identity confirms dev7; Wi-Fi and Moonraker connected. Initial idle intervals report 37.0–37.2 Hz, `dma_late=0`, and 114192 bytes free internal heap. Page-transition visual validation remains pending; these idle readings do not prove stability under interaction.

The unchanged standard-driver branch also compiled successfully for ESP32-8048S070C as dev7. That board was not flashed. The other six RGB targets have not been rebuilt locally for dev7.

The user subsequently confirmed that the image breaking stopped on dev7. This verifies the reported display fix on the connected JC8048W550, not every feature or board. Clock remained blank and the display name showed the Linux hostname; those are addressed separately in dev8.

## Dev8 identity and clock

Read-only Moonraker checks found `hostname=klipper`, while both Mainsail `general.printername` and Fluidd `uiSettings.general.instanceName` contain the configured display name. Firmware now prefers Mainsail, then Fluidd, then hostname; the Linux hostname remains in system health. Clock synchronization uses the latest Unix timestamp from `/machine/proc_stats`, with local monotonic ticking between minute refreshes. The USB installer supplies an editable browser UTC offset in minutes; an unconfigured offset defaults to UTC. It is fixed-offset, so users in DST regions must save again when their offset changes.

Dev8 compiled and flashed to JC8048W550 with hash verification. Serial confirmed the configured display name and a synchronized local clock after setting this device's UTC offset to +180 minutes. Reboot retained the offset, rediscovered the name and synchronized time again. The RGB44 driver remained unchanged. Seven installer tests and JavaScript syntax checks passed. The preceding dev7 full eight-target GitHub build passed in run 46648089560.

The user also confirmed dimming works. JC8048W550 display, touch, brightness and Moonraker connection are now marked tested and working, with that scope stated explicitly; printer motion and printing remain untested. All eight dev8 RGB builds and installer tests passed in GitHub Actions run 46650064510. Its Pages artifact (15490600075) is the source of the public firmware images.

GitHub Actions run 46640009113 passed all seven installer tests, all eight dev4 RGB builds and Pages artifact upload after the assembler configuration fix. Deployment was not run.

## Dev9 factory-install flash mode and onboarding

The dev8 full web install reproduced image drift during touch calibration. Replacing only the application with the previously working local dev8 application left `dma_late=185/185`. Replacing only the bootloader with the previously validated QIO bootloader restored `dma_late=0`. Reopening calibration with that same application and QIO bootloader also kept late DMA at zero (185–186 frames per five-second interval). Arduino QIO bootloaders still have a DIO ROM image header; the selected bootloader ELF, not that header alone, determines runtime flash mode. The factory builder now selects FlashMode=qio for JC8048W550 only. Other profiles keep their existing settings. A clean 16 MB dev9 merged image was flashed to COM4 with hash verification. Its bootloader is byte-identical to the working QIO bootloader, and the factory NVS partition is blank. Fresh boot reports dev9, calibration active, brightness 100, no configured Wi-Fi/host, the setup-required message and dma_late=0. The user confirmed the setup-required message and proceeded to test the website installation. Final visual stability confirmation for the new full image remains pending.

Empty Wi-Fi or Moonraker settings now show a setup-required header, with a touch shortcut to connection settings. Initial calibration completion and subsequent boots with missing settings open connection setup automatically. The network worker no longer announces a Wi-Fi connection attempt without an SSID. Setup instructions distinguish a missing network from a missing printer address.

The installer is renamed Klipper SmartDeck, with screen/install and printer settings side by side on desktop. Advanced options and config import are collapsed; narrow screens use a single column. Guition is included explicitly in the JC8048W550 option.

## Dev10 Wi-Fi scan and provisioning

A scan requested while STA was attempting to connect failed without returning a terminal UI event, leaving the scan button stuck. The worker now owns retries, cancels an outstanding association before scanning, handles immediate failure and timeout, and resumes connection after scan completion. USB-provisioned settings also refresh already-open form fields, so Connect cannot overwrite them with stale values. Diagnostic serial commands report scan completion and the Wi-Fi disconnect reason, without logging passwords.

JC8048W550 dev10 compiled and was app-flashed with hash verification, preserving settings. A device scan completed with five networks; the saved SSID was absent (disconnect reason 201). The user selected the actual network and confirmed Moonraker connected. Serial then reported Wi-Fi connected, Moonraker online and dma_late=0.

After reboot, dev10 automatically reconnected to Wi-Fi and Moonraker and rediscovered the printer display name, with dma_late=0.
