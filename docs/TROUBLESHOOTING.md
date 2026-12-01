# Troubleshooting and release checklist

| Problem | What to check |
|---|---|
| `cargo` or `rustc` not recognized | Install Rustup, reopen PowerShell. |
| `link.exe` missing / linker error | Visual Studio Build Tools: Desktop development with C++, Windows SDK. |
| Bridge doesn't start | Open `%LOCALAPPDATA%\VynPanel\bridge.log`; check `bridge.json`, port 8765 in use, no second bridge. |
| No Spotify session | Open desktop Spotify and play music. Test with `test-bridge.ps1`. Inspect Windows media flyout. Browser playback is not selected by default. |
| `connected:true`, but no cover | Spotify may not publish thumbnail. Retry on next track. Bridge has no cloud API fallback yet. |
| Unknown position/duration | Spotify does not always expose timeline values via GSMTC. UI shows --:--; do not invent timeline. |
| ESP32 waiting for PC | Check Wi-Fi 2.4 GHz, correct LAN IP, token, private firewall and `Test-NetConnection <PC-IP> -Port 8765` from another Windows device. Disable guest isolation only on your own trusted network if necessary. |
| White/black display | Verify `User_Setup.h`, ST7796 driver, reset/backlight GPIO, correct board. Restore known working TFT config. |
| Touch calibration hangs | Some 3248S035R revisions use a separate touch SPI bus. Confirm pin mapping; current firmware uses TFT_eSPI shared-bus touch. If separate bus, adapt touch driver (e.g. XPT2046_Touchscreen) before use. |
| Colors inverted or red/blue swapped | Try TFT_RGB_ORDER or display inversion flags for your board revision. RGB565 byte swap is already set when drawing artwork. |
| Compilation too large | Tools → Partition Scheme → Huge APP (no OTA). |
| Clock flicker or no fade | Serial Monitor 115200: check sprite allocation and free heap. If sprite fails, firmware uses direct redraw. Lower SPI speed if display corruption. |
| Wrong time | Confirm PC clock, network NTP, `TIME_ZONE` and Windows bridge status. |
| COM port busy | Close Serial Monitor and other serial tools, reconnect USB and select the actual port. |
| Text shows question marks | Built-in fonts are ASCII. Unicode fonts are planned. |

## Before releasing on GitHub

- [ ] Windows CI `cargo test` and release build passes.
- [ ] ESP32 CI compile passes for the target core and libraries.
- [ ] Windows clean install and autostart tested after logout/login.
- [ ] Spotify commands and metadata verified, including pause, next, prior and app closed.
- [ ] Wrong token rejected and Private network firewall scoped correctly.
- [ ] ESP32 reconnect tested after Wi-Fi loss and bridge restart.
- [ ] Cover colors correct, missing art fallback, memory usage stable after 50 track changes.
- [ ] Clock fade checked at minute and hour rollover. No repeated full redraw on music screen.
- [ ] Touch calibration, long press, calculator, timer and brightness tested.
- [ ] Task Manager idle CPU and RAM measured, not estimated as facts.
- [ ] No private config, credentials or generated binaries committed.

Sources for board mapping: [ESP3D](https://www.esp3d.io/esp3d-x/version_2x/hardware/esp32-3248s035r/), [Sunton pin reference](https://github.com/gin66/ESP32_projects/tree/master/boards/SUNTON-ESP32-3248S035-3.5inch), [alternate touch revisions](https://github.com/Novice130/ESP32-035-CYD-3.5-display). Libraries: [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI), [arduinoWebSockets](https://github.com/Links2004/arduinoWebSockets).
