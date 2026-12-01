# VynPanel

A minimalist ESP32-powered desktop companion featuring media controls, built-in utilities and a lightweight native Rust Windows bridge.

VynPanel is designed for the ESP32-3248S035R touchscreen. It reads Spotify playback through Windows GSMTC and communicates with the display over your local network.

No Python, browser runtime or Spotify Developer account is required.

**Version: v0.1.0 — Initial working version**

The Windows bridge, ESP32 firmware and swipe navigation have been tested on the developer's hardware.

## Features

- Minimalist black and white interface.
- Full-color album artwork.
- 24-hour clock with smooth digit fade animations.
- Real-time track and artist information.
- Playback progress and track duration.
- Previous, play/pause and next controls.
- Swipe navigation.
- Calculator.
- Standalone clock.
- Countdown timer.
- Stopwatch.
- Adjustable screen brightness.
- Touchscreen calibration.
- Native Rust Windows bridge.
- Automatic startup after Windows login.
- Local network communication.
- No SD card required.

## Navigation

| Gesture | Action |
|---|---|
| Swipe up | Open the application menu |
| Swipe down | Return to the music player |
| Tap | Select applications and controls |

The music player is displayed by default when the device starts.

## Hardware requirements

| Component | Specification |
|---|---|
| Board | ESP32-3248S035R |
| Processor | ESP32-WROOM-32 |
| Display | 3.5-inch TFT LCD |
| Resolution | 480 × 320 |
| Display driver | ST7796 |
| Touch controller | XPT2046 |
| Flash | 4 MB |
| PSRAM | None |
| Network | 2.4 GHz Wi-Fi |
| Computer | Windows 10 / Windows 11 |
| Connection | USB data cable |

Other ESP32 display boards may require different pin configurations.

## Installation

### 1. Download VynPanel

Download the repository using **Code → Download ZIP** and extract the archive.

Download the precompiled `VynPanelBridge-Windows-x64` build from a successful GitHub Actions workflow or from Releases when available.

Extract the bridge archive.

Rust does not need to be installed when using the precompiled Windows executable.

### 2. Install the Windows bridge

Open the `scripts` directory inside the extracted Windows bridge package.

Open PowerShell in that directory and run:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\install.ps1
```

The installer places VynPanel in:

```text
%LOCALAPPDATA%\VynPanel
```

The installer also displays a private bridge token and possible local IPv4 addresses.

Save the bridge token for the ESP32 configuration.

### 3. Configure Windows Firewall

Open PowerShell as Administrator and navigate to the bridge package's `scripts` directory.

Run:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\firewall.ps1
```

Expected output:

```text
Private LAN firewall rule created.
```

The firewall rule allows communication over the trusted private local network.

Default TCP port: `8765`.

### 4. Start the bridge

Run:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\start.ps1
```

### 5. Test the bridge

Open Spotify on your Windows computer and start playing music.

Run:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\test-bridge.ps1
```

The test should return JSON containing media information such as the track title, artist, album, playback position and playback status.

### 6. Install Arduino IDE

Install Arduino IDE and the ESP32 board package by Espressif Systems.

Select:

```text
Tools → Board → ESP32 Arduino → ESP32 Dev Module
```

Install the following libraries using Arduino Library Manager:

| Library | Author |
|---|---|
| TFT_eSPI | Bodmer |
| WebSockets | Markus Sattler |
| ArduinoJson (7.x) | Benoit Blanchon |

**Important:** Install `WebSockets` by Markus Sattler, not `WebSockets_Generic`.

WiFi and Preferences are included with the ESP32 board package.

### 7. Configure TFT_eSPI

Use the provided board configuration:

```text
firmware/User_Setup.h
```

Replace the `User_Setup.h` file in the installed TFT_eSPI library with the provided configuration.

Make sure the display driver, SPI pins and touch controller configuration match your hardware.

Library updates may overwrite this configuration.

### 8. Configure the ESP32

Navigate to:

```text
firmware/VynPanel/
```

Copy:

```text
Config.example.h
```

Rename the copy to:

```text
Config.h
```

Edit the following settings:

```cpp
#define WIFI_SSID "YOUR_WIFI_NAME"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#define BRIDGE_HOST "YOUR_PC_IPV4"
#define BRIDGE_PORT 8765
#define BRIDGE_TOKEN "YOUR_BRIDGE_TOKEN"
```

To find your computer's local IPv4 address, run:

```powershell
ipconfig
```

The ESP32 and Windows computer must be connected to the same trusted local network.

The default time zone is configured for Norway, including automatic daylight saving time.

Never upload your personal `Config.h` to GitHub.

### 9. Upload the firmware

1. Connect the ESP32 using a USB data cable.
2. Open `VynPanel.ino` in Arduino IDE.
3. Select ESP32 Dev Module.
4. Select the correct COM port.
5. Compile the firmware.
6. Upload the firmware.
7. Complete the touchscreen calibration when prompted.

If uploading fails because of the boot mode, hold the BOOT button while the upload connection is being established.

### 10. Test VynPanel

Start playing music in Spotify.

The display should show the current track, artist, playback controls and album artwork when available.

Swipe up to open the application menu.

Swipe down to return to the music player.

## Windows bridge management

Run these commands from the bridge package's `scripts` directory.

### Start

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\start.ps1
```

### Stop

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\stop.ps1
```

### Test

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\test-bridge.ps1
```

### Uninstall

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\uninstall.ps1
```

## Repository structure

```text
VynPanel/
├── .github/
│   └── workflows/
├── bridge/
├── docs/
├── firmware/
│   ├── VynPanel/
│   │   ├── VynPanel.ino
│   │   └── Config.example.h
│   └── User_Setup.h
├── scripts/
├── .gitignore
├── LICENSE
└── README.md
```

## Architecture

```text
Spotify Desktop
       |
Windows GSMTC
       |
VynPanel Rust Bridge
       |
Local WebSocket
       |
ESP32 Touchscreen
```

The Windows bridge retrieves media information through the Windows Global System Media Transport Controls API.

Album artwork is resized on the computer and transmitted as RGB565 image data.

The main implementation does not require Spotify Web API authentication.

## Troubleshooting

### WebSocketsClient.h not found

Install `WebSockets` by Markus Sattler using Arduino Library Manager.

### Config.h not found

Copy `Config.example.h` and rename the copy to `Config.h`.

### Touchscreen not responding

Check the TFT_eSPI pin configuration.

To force touchscreen recalibration, change the following setting in `Config.h`:

```cpp
#define FORCE_TOUCH_CALIBRATION 1
```

Upload the firmware and complete the calibration.

After calibration, change the value back to `0` and upload again.

### ESP32 cannot connect to the bridge

Check the following:

- The Windows bridge is running.
- Both devices are on the same local network.
- The computer's IPv4 address is correct.
- The bridge token is correct.
- The Windows network is configured as Private.
- The firewall rule has been created.

### Missing album artwork

Windows GSMTC may not always provide album artwork or complete playback timeline information. Availability depends on the media application.

## Security and privacy

VynPanel is intended for use on trusted private local networks.

- Never expose TCP port 8765 directly to the internet.
- Keep bridge tokens private.
- Never publish Wi-Fi credentials.
- Never commit `Config.h` or private bridge configuration files.
- WebSocket traffic is not encrypted.
- No Spotify Developer account is required.
- NTP may contact public time servers.

The bridge does not collect listening history or send it to external services.

## Additional documentation

- [Installation guide](docs/INSTALL.md)
- [Troubleshooting](docs/TROUBLESHOOTING.md)
- [Spotify API and alternatives](docs/SPOTIFY_API.md)
- [Communication protocol](docs/PROTOCOL.md)
- [GitHub publishing guide](docs/GITHUB.md)

## Version history

### v0.1.0

Initial working version.

- Windows Rust bridge.
- ESP32 music interface.
- Spotify playback information.
- Album artwork.
- Playback controls.
- Swipe-based navigation.
- Improved touch handling.
- Clock and built-in utilities.
- Windows installation and firewall scripts.

## Roadmap

- Improve touchscreen responsiveness.
- Measure CPU and RAM usage.
- Improve Unicode and long title support.
- Add optional Windows system tray controls.
- Improve connection recovery.
- Add additional applications.
- Explore optional Spotify Web API integration.

## License

Released under the MIT License.

See [LICENSE](LICENSE) for details.

VynPanel is an independent project and is not affiliated with or endorsed by Spotify, Microsoft or any other vendor. All third-party trademarks and album artwork belong to their respective owners.
