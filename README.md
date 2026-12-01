<p align="center"><img src="desktop/tray.png" width="96" height="96" alt="SmartDeck logo"></p>

![SmartDeck desktop editor](docs/editor.png)

![After Effects, Premiere Pro and OBS pages captured from SmartDeck](docs/studio-pages.png)

<div align="center">

**SmartDeck for Windows and macOS**

[![Release](https://img.shields.io/github/v/release/ozancs/smartdeck)](https://github.com/ozancs/smartdeck/releases)
[![License](https://img.shields.io/github/license/ozancs/smartdeck)](LICENSE)

</div>

---

## Overview

SmartDeck transforms ESP32-based touch screens into powerful macro control panels. Create custom buttons to execute keyboard shortcuts, launch applications, control media, run scripts, build multi-action sequences, and much more. Perfect for streamers, content creators, developers, and power users.

---

## Desktop source

Open [desktop](desktop) for the Electron main process, preload bridge, editor, translations and bundled presets. Use Windows x64, Node.js and the Visual Studio C++ build tools for native dependencies.

```powershell
cd desktop
npm ci
npm run rebuild
npm start
npm run build -- --win nsis --publish never
```

For full media and firmware functionality, copy the `resources/assets` directory from the Windows release into `desktop/assets` before building, preserving the source tree’s `firmware/boards.json`. This supplies NirCmd, esptool and the bundled firmware images.

### Add an application

Copy [the After Effects preset](desktop/presets/after_effects.json), give it a unique `meta.id` and name, and edit its buttons. Each shortcut has a label, a type of `key`, and platform-specific `combos.win` and `combos.mac`. Put the JSON in the plugins folder opened from the app, then restart SmartDeck. Use a Script button for a program that exposes a CLI. Share the JSON along with any required scripts.

New installations open with three icon pages. For an existing deck, choose **Presets → Add studio pages** to append them. Hover over a key or toolbar icon to see its action.

## Studio controls

- **Timeline jog.** In knob settings, select **Jog by frame (active editor)** for both directions. Slow turns move one frame and larger turns step through several. Premiere Pro and Resolve use their default frame shortcuts with the timeline focused. After Effects uses Page Up and Page Down, or its scripting API with the optional bridge below. Add the **Jog / Zoom** button from the After Effects preset to switch the dial between frames and timeline zoom.
- **After Effects bridge.** Download [SmartDeck-Jog.jsx](desktop/integrations/SmartDeck-Jog.jsx). In After Effects, enable **Allow Scripts to Write Files and Access Network**, then choose **File → Scripts → Run Script File**. Run it once per AE session and open a composition. The dial adjusts the active composition time directly. The bridge exchanges frame counts through local files.
- **OBS feedback.** Enable the WebSocket server in OBS, open **Studio** in SmartDeck, enter its port and password, and connect. Add **Record** and **Stream** from the OBS preset or use the Studio panel. Starting or stopping outputs from OBS also updates SmartDeck. The encoder ring turns red during recording, green during streaming, and returns to the page color when both stop.
- **Device diagnostics.** Open **Studio → Read device** to see CPU, free heap, SD and uptime. Tap a physical button to identify its page and index. Rotate the encoder to see its angle and choose **Zero angle here** for a relative reading.

## Supported Devices

The [desktop build](https://github.com/ozancs/smartdeck/actions/workflows/firmware.yml) packages the original JC8048W550 firmware and experimental display targets. The [display reference](docs/displays.md) lists supported revisions, manufacturer documents and the CYD pin map.

| Device | Description |
|--------|-------------|
| **Guition JC8048W550** | 5" 800x480 Capacitive, ESP32-S3 ([AliExpress](https://www.aliexpress.us/item/3256806529267135.html)) |

> **Important**: SmartDeck is designed and optimized specifically for the **Guition JC8048W550** display. All 3D printed enclosure files, rotary encoder mounting, and default configurations are tailored for this device.

### Adapting for Other Displays

SmartDeck is open source and can be adapted for other ESP32-based displays. To use a different screen:

1. Download the Arduino source files from this repository
2. Install **ESP32 Board Package v2.0.17** in Arduino IDE
3. Modify the following files for your display:
   - `config.h` - Screen resolution, pin definitions, touch configuration
   - `Arduino_GFX_dev_device.h` - Display driver and initialization settings
4. Compile and upload to your device

> Community contributions for other displays are welcome! If you successfully adapt SmartDeck for a different screen, consider submitting a PR.

---

## Bill of Materials (BOM)

> **Note**: The following parts are required to build the complete SmartDeck with rotary encoder. The display itself is sold separately - see "Supported Devices" above.

| Part | Description | Link |
|------|-------------|------|
| **Guition JC8048W550** | 5" ESP32-S3 Capacitive Display (Main unit) | [AliExpress](https://www.aliexpress.us/item/3256806529267135.html) |
| **AS5600 Magnetic Encoder** | Rotary encoder module with magnet included | [AliExpress](https://tr.aliexpress.com/item/1005009252608246.html) |
| **NeoPixel RGB LED Ring** | 16-LED WS2812 ring (53mm inner, 66mm outer) | [AliExpress](https://tr.aliexpress.com/item/33039423907.html) |
| **25×52×15 Ball Bearing** | Deep-groove ball bearing for smooth rotation | [Link](https://simmering.pl/en/deep-groove-ball-bearings/28183-6205-zz-nectech-25x52x15-deep-groove-ball-bearing.html) |
| **6×3mm Neodymium Magnets** | Round magnets for encoder (80-150 pcs) | [Temu](https://www.temu.com/tr/80-150pcs-6x3mm-round-magnets-strong-neodymium--mini-refrigerator-whiteboard-magnets-durable-metal-construction-for-office-kitchen-fridge-organization-magnets-for-fridge-kitchen-accessories-sleek-metallic---magnets-g-601101415928711.html) |
| **1.25mm to Dupont Cable** | 4-pin cable for 5V, GND, external pins (2 pcs) | [AliExpress](https://tr.aliexpress.com/item/1005006621865408.html) |
| **90° USB-C Adapter** | Right-angle Type-C male to female (40Gbps preferred) | [AliExpress](https://tr.aliexpress.com/item/1005006997812852.html) |
| **Screws** | Assorted screws for assembly | [Temu](https://www.temu.com/goods.html?_bg_fs=1&goods_id=601099519474986&sku_id=17592228808109) / [AliExpress](https://www.aliexpress.us/item/3256804422855415.html) |
| **Cables & Wires** | General-purpose wires for connections | — |
| **Soldering Iron** | For wiring and assembly | — |
| **Tape** | Insulation tape for cable management | — |

### 3D Printed Parts

STL files for the enclosure are available in the `/3d_print_files` folder.

---
![JC8048W550 inside the printed enclosure, with wiring labels](docs/enclosure.jpg)


## Key Features

### **13 Button Action Types**

![Button editor](docs/button.png)

| Action | Description |
|--------|-------------|
| **HotKey** | Keyboard shortcuts (CTRL+C, ALT+TAB, etc.) |
| **Page** | Navigate between button pages |
| **Toggle** | Two-state buttons with visual feedback |
| **Text** | Type text with optional realistic typing simulation |
| **Open App** | Launch applications |
| **Timer** | Countdown timers with notifications |
| **Script** | Execute command-line scripts |
| **Website** | Open URLs in browser |
| **Media** | Play/pause, volume, track controls |
| **Mouse** | Click, double-click, move, drag |
| **Counter** | Increment/decrement with long-press reset |
| **Sound** | Play audio files with volume control |
| **Multi-Action** | Chain multiple actions in sequence |

### **Multi-Action Builder**

Create complex macros by chaining actions together:

- **Delay** - Wait between actions (ms precision)
- **HotKey** - Press key combinations
- **Text** - Type text strings
- **Open App** - Launch programs
- **Website** - Open URLs
- **Script** - Run commands
- **Media** - Media controls
- **Sound** - Play audio
- **Mouse** - Mouse operations
- **Go to Page** - Switch pages

Drag & drop interface for easy sequence building.

### **Rotary Encoder Support**

- Volume control, scrolling, zooming
- Customizable actions for clockwise/counter-clockwise
- LED color feedback per page
- Adjustable sensitivity
- Modifier key combinations (ALT+Scroll, CTRL+Scroll)

### **Full Customization**

- **100,000+ Icons** via Iconify integration
- **Local Images** with built-in crop & scale editor
- **Custom Colors** for background, text, icon, stroke, shadow
- **Text Positioning** - Top, middle, bottom alignment
- **Per-Button Styling** - Every button fully customizable

### **7 Languages**

English • Türkçe • Deutsch • Español • Français • 日本語 • 中文

### **Smart Features**

- **Auto-Connect** - Automatic device detection and reconnection
- **Smart Upload** - Only uploads changed files (faster sync)
- **App-Based Pages** - Auto-switch pages based on active application
- **Sleep/Wake** - Configurable screen timeout with tap-to-wake
- **Preview Mode** - Test buttons without device (right-click → Test)
- **Undo/Redo** - Full history with up to 50 steps
- **Drag & Drop** - Reorder buttons and pages intuitively
- **System Tray** - Minimize to tray, start minimized option

### **Built-in Presets**

Ready-to-use shortcuts for:

- Adobe Suite (Photoshop, Premiere, After Effects, Illustrator)
- 3D Software (Blender, Cinema 4D)
- DAWs (FL Studio, DaVinci Resolve)
- Streaming (OBS Studio)
- Development (VS Code)
- General (Chrome, Discord, VLC, Spotify)

---

## Getting Started

### Requirements

- Windows 10/11 x64 or an Apple Silicon Mac
- Guition JC8048W550 (or compatible ESP32 display)

### Installation

1. Download latest release from [Releases](https://github.com/ozancs/smartdeck/releases)
2. On Windows, run the installer. On Mac, open the DMG and drag Smart Deck to Applications. Grant Accessibility permission to send shortcuts. The macOS package is ad-hoc signed and not notarized.
3. Connect device via USB
4. Flash firmware using **Install Firmware** button
5. Start creating!

---

## How It Works

```
┌─────────────────┐     USB/Serial     ┌──────────────────┐
│  SmartDeck App  │ ◄───────────────► │  ESP32 Device    │
│  (Electron)     │    115200 baud     │  (Touch Screen)  │
└─────────────────┘                    └──────────────────┘
        │                                       │
        ▼                                       ▼
   Button Config                          Display & Touch
   Action Execute                         Button Rendering
   Serial Commands                        Touch Events
```

### Connection Flow

1. App scans for COM ports automatically
2. Sends PING, waits for PONG handshake
3. Syncs configuration to device
4. Receives touch events in real-time
5. Auto-reconnects on disconnect

---

## Settings



| Category | Options |
|----------|---------|
| **Device** | Name, resolution, grid size, colors |
| **Screen** | Brightness, sleep timeout |
| **Knob** | LED colors per page, sensitivity, actions |
| **Startup** | Launch with Windows, start minimized |
| **Close** | Exit or minimize to tray |
| **Sound** | Toggle sound, timer notification |
| **Language** | 7 language options |

---

## Firmware Installation

1. Click **Install Firmware**
2. Select screen model
3. Choose COM port
4. Click **START FLASHING**
5. Wait for completion (~60 seconds)

> Do not unplug during flashing!

---

## What's New in v2.5.1

- Multi-Action Builder with drag & drop
- Rotary encoder support with LED feedback
- Preview/Test mode (right-click menu)
- Start minimized to system tray
- Unicode path support (Turkish characters, etc.)
- App-based automatic page switching
- Smart upload (only changed files)
- Serial debug monitor
- Improved auto-reconnect stability
- Full internationalization for all UI elements

---

## Contributing

Contributions welcome! 

- **Bug Reports**: Open an issue with reproduction steps
- **Feature Requests**: Describe your idea in an issue
- **New Device Support**: Fork, adapt firmware, submit PR

## License

This project is open source. See [LICENSE](LICENSE) for details.

## Acknowledgments

- [Iconify](https://iconify.design/) - Icon library
- [NirCmd](https://www.nirsoft.net/utils/nircmd.html) - Audio control utilities
- [Electron](https://www.electronjs.org/) - Application framework
- [@jitsi/robotjs](https://github.com/nicktgr15/robotjs) - Keyboard/mouse automation

---

<div align="center">

[Download](https://github.com/ozancs/smartdeck/releases) · [Issues](https://github.com/ozancs/smartdeck/issues)

Maintained by [ozancs](https://github.com/ozancs)

</div>
