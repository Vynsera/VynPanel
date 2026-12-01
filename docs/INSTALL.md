# Installasjon – Windows + ESP32

Dette er en utviklingsversjon. Gjør stegene i rekkefølge. Du skal ikke trenge Python eller en Spotify Developer-app. Det ferdige Rust-programmet starter automatisk når du logger inn på Windows.

## 1. Windows bridge

### A. Installer byggeverkøy (én gang)

Installer [Rust](https://rustup.rs/) og [Visual Studio Build Tools](https://visualstudio.microsoft.com/visual-cpp-build-tools/). I Visual Studio Installer velger du **Desktop development with C++**, MSVC x64/x86 og Windows SDK. Du trenger ikke full Visual Studio. Alternativt i PowerShell:

```powershell
winget install --id Rustlang.Rustup -e
winget install --id Microsoft.VisualStudio.2022.BuildTools -e
```

Åpne Visual Studio Installer og kontroller at C++-arbeidsbelastningen er installert. Lukk og åpne PowerShell igjen. Sjekk:

```powershell
rustc --version
cargo --version
rustup default stable-x86_64-pc-windows-msvc
```

Har du lastet ned en ferdigbygget Windows-EXE fra din egen GitHub Actions-kjøring, kan du hoppe over byggeverkøyene. Bruk `install.ps1 -ExePath` som vist under. Ingen Python, ingen separat Rust-runtime ved vanlig kjøring.

### B. Bygg og installer

Pakk ut ZIP-filen. Åpne prosjektmappen i File Explorer. Skriv `powershell` i adressefeltet og trykk Enter. Kjør:

```powershell
cd bridge
cargo build --release
cd ..
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\install.ps1
```

ExecutionPolicy Bypass gjelder bare den nye PowerShell-prosessen; les skriptene før kjøring. Installasjonen kopierer programmet til `%LOCALAPPDATA%\VynPanel`, genererer en privat token og lager snarvei i Windows Startup. Token og mulige IP-adresser vises i terminalen. Ta vare på tokenen lokalt. Ikke legg den på GitHub eller vis den i TikTok-videoen.

Hvis du bruker en EXE fra GitHub Actions, finn filen på disken og kjør fra prosjektmappen:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\install.ps1 -ExePath "C:\path\to\vynpanel-bridge.exe"
```

### C. Tillat tilkobling på lokalnettet

På ditt eget hjemmenett må Windows-nettverksprofilen være **Private**. Gå til Settings → Network & internet → Wi-Fi/Ethernet → Network profile. Ikke endre profil på offentlige nett eller jobbnett. Åpne PowerShell **Run as administrator** med samme konto som du installerte med, og gå til prosjektmappen. Kjør:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\firewall.ps1
```

For strengere tilgang, hvis ESP32 har fast adresse:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\firewall.ps1 -EspAddress 192.168.1.50
```

Ikke åpne porten på ruteren. Ikke tillat Public networks. Ved administratorkonto med annet brukernavn må filstien til den opprinnelige brukerens LocalAppData brukes manuelt.

### D. Test Spotify

Åpne **Spotify desktop app** og spill en sang. I vanlig PowerShell, fra prosjektmappen:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\test-bridge.ps1
```

Forvent et JSON-objekt med `media.connected = true`, `title`, `artist`, `playing`, `has_cover`, `position_ms`, `duration_ms`. Hvis Spotify ikke leverer varighet, er den 0. Test styring:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\test-bridge.ps1 -Command toggle
```

Sjekk at Spotify faktisk endrer avspillingsstatus. `bridge.log` ligger i installasjonsmappen. Det er en WebSocket-server, så vanlig nettleser på localhost:8765/status fungerer ikke. Bruk testskriptet.

## 2. ESP32 firmware

### A. Installer Arduino IDE

Last ned [Arduino IDE 2](https://www.arduino.cc/en/software). Åpne File → Preferences. Legg dette inn i Additional boards manager URLs:

```
https://espressif.github.io/arduino-esp32/package_esp32_index.json
```

Åpne Boards Manager og installer **esp32 by Espressif Systems**, gjerne 3.2.0 (CI-versjonen). Under Library Manager installerer du:

| Bibliotek | Utvikler / versjon brukt i CI |
|---|---|
| TFT_eSPI | Bodmer / 2.5.43 |
| WebSockets | Markus Sattler / 2.6.1 |
| ArduinoJson | Benoit Blanchon / 7.3.1 |

WiFi og Preferences følger ESP32-kjernen. Ingen LVGL, SD-kort eller Python nødvendig. Hvis USB-porten ikke dukker opp, sjekk Device Manager og bruk data-USB-kabel. Installer kun driver for USB-brikken din fra produsenten dersom den faktisk mangler (CH340/CH341 eller CP210x avhengig av revisjon).

### B. Konfigurer TFT_eSPI

Om du allerede har et fungerende TFT_eSPI-oppsett for 3,5-tommersskjermen, ta vare på det. Ellers finn Arduino Sketchbook-plasseringen under File → Preferences, vanligvis `Documents\Arduino`.

1. Åpne `libraries\TFT_eSPI`.
2. Ta en backup av den originale `User_Setup.h`.
3. Kopier prosjektets `firmware\User_Setup.h` dit.
4. Kontroller at `User_Setup_Select.h` inkluderer `User_Setup.h` og ikke en annen setup-fil.

Inkludert oppsett: ST7796, 320×480 native, landskap via `setRotation(1)`, SPI MOSI 13, MISO 12, CLK 14, CS 15, DC 2, baklys 27, touch CS 33. Det er standard felles SPI-variant for R-modellen. Andre revisjoner kan ha separat touch-buss. Bruk ditt fungerende oppsett hvis det avviker. TFT_eSPI-oppdateringer kan overskrive oppsettet.

### C. Legg inn Wi-Fi og token

Åpne `firmware\VynPanel`. Kopier `Config.example.h` til **`Config.h`** (ikke endre eksempelfilen). Rediger:

```cpp
#define WIFI_SSID "YOUR_WIFI"
#define WIFI_PASSWORD "YOUR_PASSWORD"
#define BRIDGE_HOST "192.168.1.100"
#define BRIDGE_PORT 8765
#define BRIDGE_TOKEN "TOKEN_FROM_INSTALLER"
```

Finn riktig IPv4-adresse i `ipconfig` på PC-en, under aktivt Wi-Fi/Ethernet-nettverkskort. Ikke bruk WSL, Hyper-V, VPN eller localhost-adressen. Sett gjerne DHCP-reservasjon i ruteren for PC-en. ESP32 må være på 2.4 GHz; PC kan bruke Ethernet eller 5 GHz hvis samme LAN. Firmware støtter norsk tidssone med automatisk sommertid via `TIME_ZONE`. Den kan få klokketid fra PC-en selv om NTP er utilgjengelig.


## 3. Upload and test

1. Åpne `VynPanel.ino` i Arduino IDE. Velg Tools → Board → ESP32 Arduino → **ESP32 Dev Module** (ikke S3). Flash size 4 MB, standard partition (eventuelt Huge APP hvis programmet ikke får plass), PSRAM Disabled, Upload speed 115200 eller 460800.
2. Velg riktig COM-port. Klikk Verify (✓). Hvis kompilering feiler, se feilmeldingen og [feilsøking](TROUBLESHOOTING.md). Klikk Upload (→). Hold BOOT mens opplasting starter hvis automatisk reset ikke fungerer.
3. Ved første oppstart kommer touchkalibrering. Trykk på punktene, med finger eller touchpenn. Den lagres i intern flash. Ingen SD nødvendig.
4. Spotify-siden vises automatisk. Spill musikk på PC-en. Se om sang, artist og cover oppdateres. Test forrige, pause og neste. Vent til minuttskifte og se om faden fungerer jevnt.
5. Hold fingeren i ro på skjermen i tre sekunder. Appmenyen skal åpne. Test kalkulator, klokke, stoppeklokke og nedtelling. Hold igjen i tre sekunder for å gå tilbake til Music.
6. Start PC-en på nytt, logg inn og åpne Spotify. Bridge skal starte uten konsollvindu. Kontroller Task Manager → Details → `vynpanel-bridge.exe`.

## 4. Administrer bridge

Fra prosjektmappen:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\stop.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\start.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\uninstall.ps1
```

Avinstallering fjerner autostart og stopper programmet. Legg til `-RemoveFiles` for å fjerne installasjonsmappen og token. Fjern også brannmurregelen i administrator-PowerShell:

```powershell
Remove-NetFirewallRule -Name VynPanel-Private-LAN
```

Konfigurasjon: `%LOCALAPPDATA%\VynPanel\bridge.json`. Stopp bridge før du redigerer. For ny token, generer en tilfeldig verdi (`[Guid]::NewGuid().ToString('N')` to ganger sammen), oppdater både PC og ESP32, og restart. Eventuelle porter må endres begge steder og i brannmuren.

## 5. Måle ressursbruk

Task Manager → Details: se CPU, Memory (active private working set) og eventuelt GPU. Test etter 60 sekunder i ro, under låtbytte og mens cover overføres. Bridge bruker ikke GPU-rendering. CPU/RAM er ikke målt ennå, så ikke annonser tall før du har faktiske målinger. Ingen tray-GUI er inkludert i denne versjonen; programmet administreres med skriptene.
