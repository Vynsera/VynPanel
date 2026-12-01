# VynPanel

A minimal desk companion built for the ESP32-3248S035R. A native Rust Windows bridge reads Spotify playback via Windows GSMTC and communicates with the touchscreen over your local network. No Python, browser runtime, or Spotify Developer account is required for the main implementation.

> **Development preview (v0.1.0).** Source code, setup scripts and build workflow are provided. The project has not yet been compiled or tested on the physical display or Windows in the environment where it was prepared. Run the CI and hardware checklist before publishing a release. Spotify may omit cover art or playback timeline information; those fields cannot be guaranteed.

## Features

- Black and white interface with original full-color album artwork.
- 24-hour clock with a 600 ms fade of changing digits, no repeated full-screen clearing on the music page.
- Track, artist, elapsed time, duration, previous / play-pause / next touch controls.
- Music page on boot. Hold anywhere for 3 seconds to open apps; hold again to return to Music.
- Calculator, standalone clock, countdown timer, stopwatch and brightness settings.
- Native Windows executable, automatic startup after login, no persistent console window in release mode.
- Event-driven media updates with a five-second safety refresh, cached RGB565 cover art, WebSocket transport with a private pairing token. Resource usage has not been benchmarked.

## Hardware

ESP32-3248S035R (ESP32-WROOM-32, ST7796 480×320 LCD, XPT2046 resistive touch, 4 MB flash, no PSRAM), USB data cable and Windows 10 (1809 or later) / Windows 11 PC with the Spotify desktop application. The ESP32 requires 2.4 GHz Wi-Fi on the same trusted LAN as the PC. No SD card needed. Some boards use a different touch pin mapping; the included setup assumes shared SPI.

## Quick start

1. [Install the Windows bridge](docs/INSTALL.md#1-windows-bridge).
2. [Configure Arduino IDE and the display](docs/INSTALL.md#2-esp32-firmware).
3. [Upload the sketch, calibrate touch and test Spotify](docs/INSTALL.md#3-upload-and-test).
4. [Read the troubleshooting guide](docs/TROUBLESHOOTING.md) if something fails.

**Norwegian setup instructions:** [INSTALL.md](docs/INSTALL.md). [Spotify API and alternatives](docs/SPOTIFY_API.md). [Protocol](docs/PROTOCOL.md). [Publishing to GitHub](docs/GITHUB.md).

## Repository structure

```
bridge/                  Rust Windows application and example configuration
firmware/VynPanel/    Arduino sketch and example private configuration
firmware/User_Setup.h    TFT_eSPI board configuration
scripts/                 Install, autostart, firewall, test, uninstall
.github/workflows/       Windows build/test and ESP32 compile checks
docs/                    Installation, architecture, API and troubleshooting
```

## Design

```text
┌──────────────────────────────────────────────┐
│ 22:41                         ┌────────────┐ │
│ TUESDAY, 01 DECEMBER          │            │ │
│                               │ ALBUM ART  │ │
│ NOW PLAYING                   │ (color)    │ │
│ After Dark                    │            │ │
│ Mr.Kitty                      └────────────┘ │
│ ━━━━━━━━━━━━━━────────────────────────────── │
│ 01:42                                 04:17  │
│              ◀|        Ⅱ        |▶           │
└──────────────────────────────────────────────┘
```

Layout is illustrative. Long titles are truncated; the built-in TFT fonts use a limited character set. Album art is resized on the PC and transferred as RGB565, not re-decoded on the display.

## Security and privacy

Use only on a trusted private LAN. The token protects against casual unauthorized clients; traffic is plain WebSocket, not encrypted. Never forward TCP port 8765 to the internet. The local firewall script restricts access to Private networks and the local subnet; you can restrict it to the ESP32 IP. The bridge only selects Spotify by default and does not collect listening history or send data to external services. NTP can contact public time servers. Keep `Config.h`, pairing tokens and Wi-Fi passwords out of GitHub. No real user credentials are included.

## Roadmap

- Verify hardware, measure idle CPU/RAM and tune touch/fade.
- Improve Unicode fonts and long title handling.
- Add optional system tray UI.
- Explore official Spotify Web API backend (not implemented in this version).

Not affiliated with or endorsed by Spotify, Microsoft, or any other vendor. Spotify is a trademark of its respective owner. Do not distribute copyrighted album art as repository assets. The software license covers the project code, not third-party trademarks or content.
