# Troubleshooting

This guide covers VynPanel v0.1.0 on Windows and the ESP32-3248S035R. Begin with the [installation guide](INSTALL.md). Work through one issue at a time.

## 1. Compilation errors

### `WebSocketsClient.h: No such file or directory`

Install **WebSockets by Markus Sattler** in Arduino IDE → Library Manager. `WebSockets_Generic` is a different library and is not the required dependency. Verify the sketch again.

### `Config.h: No such file or directory`

Open `firmware/VynPanel/`. Copy `Config.example.h` to `Config.h` in that same directory. Enter your Wi-Fi settings, PC IPv4 address, port and Bridge token. Check that Windows did not save the file as `Config.h.txt`. Do not commit or upload `Config.h`.

### Other missing libraries

Install TFT_eSPI by Bodmer and ArduinoJson 7.x by Benoit Blanchon. WiFi and Preferences are part of the ESP32 board package by Espressif Systems. See the version table in [INSTALL.md](INSTALL.md).

## 2. ESP32 upload problems

Select **ESP32 Dev Module**, 4 MB flash, PSRAM Disabled, and the correct COM port. Use a USB data cable. Close other programs using the serial port. If the upload cannot enter bootloader mode, hold BOOT while Arduino IDE begins connecting, then release once writing starts. Try upload speed 115200 if necessary.

If no port is available, check Windows Device Manager and the USB driver for your board revision. If a sketch exceeds the application partition, consider Huge APP as described in INSTALL.md.

## 3. Blank, incorrect or rotated display

Check that the installed TFT_eSPI library uses the correct `User_Setup.h`. The supplied setup targets the ST7796 320×480 display with landscape rotation and backlight pin 27. Keep a known-working board-specific setup if the provided one is not compatible. Check `User_Setup_Select.h` and recompile after changing library settings.

## 4. Touch does not respond or swipe fails

The first working version uses swipe navigation, not a three-second hold:

- Swipe up to open Applications.
- Swipe down to return to Music.
- Tap buttons and app tiles normally.

Make a deliberate vertical swipe and lift your finger. If tapping or swiping does not register, first force a fresh calibration by setting this in your local `Config.h`:

```cpp
#define FORCE_TOUCH_CALIBRATION 1
```

Upload, then touch the calibration points. Set the value back to `0` and upload again to avoid recalibrating on every boot. Calibration data are stored in internal flash.

If the issue persists, verify the touch controller and SPI configuration. The supplied configuration assumes the shared-SPI XPT2046 variant with touch CS 33. Other revisions may differ. Test touch separately with a minimal TFT_eSPI sketch (save it separately so you do not overwrite VynPanel):

```cpp
#include <TFT_eSPI.h>
TFT_eSPI tft;
uint16_t calibration[5];

void setup() {
  Serial.begin(115200);
  pinMode(27, OUTPUT);
  digitalWrite(27, HIGH);
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  tft.calibrateTouch(calibration, TFT_WHITE, TFT_BLACK, 15);
  tft.setTouch(calibration);
  tft.fillScreen(TFT_BLACK);
}

void loop() {
  uint16_t x, y;
  if (tft.getTouch(&x, &y, 300)) {
    tft.fillCircle(x, y, 5, TFT_GREEN);
    Serial.printf("X: %u Y: %u\n", (unsigned)x, (unsigned)y);
  }
  delay(20);
}
```

Open Serial Monitor at 115200 baud. A working test should draw green dots and print coordinates. If the test works but VynPanel does not, the issue may be calibration data, gesture handling or application timing rather than the touchscreen hardware. Return to the VynPanel sketch after testing.

## 5. Windows Bridge does not start

Open PowerShell in the extracted Windows package's `scripts` directory and run:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\start.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\test-bridge.ps1
```

Check Task Manager → Details for `vynpanel-bridge.exe`. Inspect `%LOCALAPPDATA%\VynPanel\bridge.log` if available. If the installation is missing, run `install.ps1` according to INSTALL.md. Keep the `bridge` and `scripts` directories together in the extracted package.

If a PowerShell script is blocked, use the documented process-scoped `-ExecutionPolicy Bypass` command only after reviewing the script. Do not disable security settings permanently.

## 6. Bridge works on PC but ESP32 cannot connect

Check that both devices are on the same trusted local network. ESP32 must use 2.4 GHz Wi-Fi. Verify `BRIDGE_HOST` using `ipconfig`, select the active physical network adapter and use an IPv4 address without `http://`. Check port 8765 and confirm that the token matches the local Bridge configuration exactly.

Check whether Bridge is listening:

```powershell
Get-NetTCPConnection -LocalPort 8765 -State Listen -ErrorAction SilentlyContinue
```

If the local test succeeds, but the ESP32 still cannot connect, check Windows network profile, firewall and Wi-Fi client isolation. On a trusted private home network, run the firewall script from an administrator PowerShell in `scripts`:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\firewall.ps1
```

Do not disable Windows Firewall or forward port 8765 on the router. If the PC address changes, update `Config.h` and upload again, or set up a DHCP reservation.

## 7. Spotify information or controls are missing

Open Spotify Desktop on the Windows PC and play a song. The current implementation uses Windows GSMTC, not the Spotify Web API. No developer account or OAuth setup will fix a missing local Windows media session.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\test-bridge.ps1
```

Look for `media.connected = true`, title and artist. Test a playback command if desired:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\test-bridge.ps1 -Command toggle
```

If the Windows media session omits artwork, duration or position, VynPanel may show a placeholder or incomplete progress. Other playback devices and browser sessions are not guaranteed to be supported.

## 8. Clock is incorrect

Check `TIME_ZONE` in `Config.h` and the Windows system clock. Firmware can synchronize from NTP or the connected Bridge. After a cold boot without a valid time source, the device may display `--:--` until it synchronizes. A disconnected clock can continue from its last synchronized time while powered, but this does not guarantee time retention after power loss.

## 9. Autostart or updates

After rebooting Windows and logging in, verify the Bridge process in Task Manager. If it is not running, start it manually and review the installation and Startup configuration. Use `stop.ps1` before replacing the installed program or changing `bridge.json`. Follow INSTALL.md for token rotation and uninstall instructions.

## Reporting a problem

When opening a GitHub issue, include board model, Arduino IDE and ESP32 core versions, library versions, VynPanel version, relevant error messages and steps to reproduce. Remove Wi-Fi passwords, pairing tokens, personal media information and any other private configuration before posting logs or screenshots.
