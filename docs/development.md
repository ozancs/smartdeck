# Developing SmartDeck

## Run the desktop editor

The [Electron app](../desktop) contains the main process, preload bridge, editor, translations and presets. Use Node.js 22 and npm. Windows x64 builds use the Visual Studio C++ build tools for native modules. On an Apple Silicon Mac, install the Xcode command line tools.

From the repository root:

```sh
cd desktop
npm ci
npm run rebuild
npm start
```

## Package a desktop build

On Windows x64, run this from the desktop directory:

```sh
npm run build -- --win nsis --x64 --publish never
```

The editor can run before all hardware assets are present. For a Windows build with media controls and flashing, copy the NirCmd helpers and esptool from the installed release's `resources/assets` into the matching paths under `desktop/assets`. Populate firmware folders from the release or compile them below. Keep the source checkout's [board catalog](../desktop/assets/firmware/boards.json).

For an Apple Silicon DMG, follow the **mac** job in the [build workflow](../.github/workflows/firmware.yml). It builds a native esptool helper, packages the Electron app, applies an ad-hoc signature and verifies the disk image. The Windows and Mac jobs both launch the packaged editor and check the bundled firmware profiles.

## Add an application

Copy the [After Effects preset](../desktop/presets/after_effects.json). Give it a unique `meta.id` and name, then edit its buttons. A keyboard action uses `type: "key"` with separate Windows and macOS shortcuts.

```json
{
  "label": "Save",
  "type": "key",
  "combos": { "win": "CTRL+S", "mac": "GUI+S" }
}
```

Open the plugins folder from SmartDeck, put your preset JSON there and reload plugins. Drag an action onto a deck page to try it. For an app with a command-line interface, use a Script action and share the script alongside the preset. The [After Effects jog bridge](../desktop/integrations/SmartDeck-Jog.jsx) is an example of direct application integration.

## Build firmware for a display

Install Arduino CLI, the Espressif ESP32 core **2.0.17** and Python with pyserial. From the repository root, build the original display profile:

```sh
python tools/build_firmware.py JC8048W550
```

The [build script](../tools/build_firmware.py) compiles the sketch and assembles the flash segments in the board's folder under `desktop/assets/firmware`. Use `--help` to list board targets or `--output` to export elsewhere.

To add a display, check its exact revision against the [display reference](displays.md). The [sketch directory](../JC8048W550/Arduino/smart_deck) contains the screen configuration, display drivers, touch handling and storage pin routing. Register the target in the build script and board catalog, and include manufacturer pinout references. Report compile results and physical hardware tests separately.

## Check your changes

From the repository root:

```sh
node tools/test_studio.cjs
```

The [packaged app test](../tools/smoke_windows.cjs) runs on both desktop platforms in CI. It checks the starter pages, toolbar icons, plugin scanning, serial port enumeration and bundled firmware files.

SmartDeck uses [Electron](https://www.electronjs.org/) for the desktop app, [RobotJS](https://github.com/jitsi/robotjs) for keyboard and mouse input, [Iconify](https://iconify.design/) for icons and [NirCmd](https://www.nirsoft.net/utils/nircmd.html) for Windows utilities.
