# Installasjon – Windows + ESP32

VynPanel v0.1.0 er den første fungerende versjonen. Windows Bridge, firmware og swipe-navigasjon er testet på utviklerens maskinvare. Andre maskinvarevarianter kan kreve tilpasninger. Du trenger ikke Python, Spotify Developer-konto eller Spotify Web API.

## 1. Windows bridge

### A. Last ned ferdigbygget program (anbefalt)

Last ned kildekoden fra GitHub via **Code → Download ZIP**, og pakk ut ZIP-filen. Last også ned `VynPanelBridge-Windows-x64` fra en vellykket GitHub Actions-kjøring under **Actions → Build checks → Artifacts**, eller fra Releases dersom pakken er publisert der.

Pakk ut Windows-pakken. Behold mappene `bridge` og `scripts` sammen. Du trenger ikke Rust eller Visual Studio Build Tools når du bruker den ferdigkompilerte pakken.

### B. Installer Bridge

Åpne `scripts` i den utpakkede Windows-pakken. Skriv `powershell` i adressefeltet i Filutforsker, og trykk Enter. Les skriptene før kjøring.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\install.ps1
```

Installasjonen kopierer programmet til `%LOCALAPPDATA%\VynPanel`, genererer en privat token og oppretter autostart ved innlogging. Terminalen viser installasjonsplassering, token, port 8765 og mulige IPv4-adresser. Behold token lokalt. Ikke del den i skjermbilder, videoer eller på GitHub.

`ExecutionPolicy Bypass` gjelder bare den nye PowerShell-prosessen, ikke en permanent endring av systemets policy.

### C. Konfigurer brannmur

Bruk kun et pålitelig privat lokalnett. Kontroller at Windows-nettverksprofilen er **Private** under Settings → Network & internet → Wi-Fi/Ethernet → Network profile. Ikke endre profilen på offentlige nett eller jobbnett.

Åpne PowerShell med **Run as administrator**, med samme brukerkonto, og naviger til Windows-pakkens `scripts`-mappe. Kjør:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\firewall.ps1
```

Forventet resultat:

```text
Private LAN firewall rule created.
```

For strengere tilgang kan du begrense regelen til ESP32-ens faste IP-adresse, for eksempel:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\firewall.ps1 -EspAddress 192.168.1.50
```

Bruk den faktiske adressen i stedet for eksempelet. Ikke åpne TCP-port 8765 på ruteren eller for offentlige nett. Ved bruk av en annen administratorkonto må stien til den opprinnelige brukerens LocalAppData håndteres manuelt.

### D. Start og test Bridge

Gå tilbake til vanlig PowerShell i `scripts`-mappen. Start programmet:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\start.ps1
```

Åpne Spotify Desktop og spill en sang. Kjør:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\test-bridge.ps1
```

En vellykket test returnerer et JSON-objekt av typen `status`, med `media.connected = true`, sangtittel, artist, album og avspillingsstatus. `has_cover`, `position_ms` og `duration_ms` avhenger av hva Windows-medieøkten rapporterer. Varighet 0 betyr at varighet ikke er tilgjengelig.

Test eventuelt avspillingskontroll:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\test-bridge.ps1 -Command toggle
```

Kontroller at Spotify endrer avspillingsstatus. `bridge.log` ligger i installasjonsmappen. Dette er en WebSocket-server; en vanlig nettleserforespørsel til `/status` er ikke en gyldig test.

### E. Alternativ: bygg fra kildekode

Dette er bare nødvendig dersom du vil bygge eller utvikle Windows-programmet selv.

Installer [Rust](https://rustup.rs/) og [Visual Studio Build Tools](https://visualstudio.microsoft.com/visual-cpp-build-tools/). Velg **Desktop development with C++**, MSVC x64/x86 og Windows SDK. Alternativt kan installasjonsprogrammene hentes med:

```powershell
winget install --id Rustlang.Rustup -e
winget install --id Microsoft.VisualStudio.2022.BuildTools -e
```

Kontroller C++-arbeidsbelastningen i Visual Studio Installer. Åpne et nytt PowerShell-vindu:

```powershell
rustc --version
cargo --version
rustup default stable-x86_64-pc-windows-msvc
```

Kjør fra prosjektroten:

```powershell
cd bridge
cargo build --release
cd ..
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\install.ps1
```

For en separat ferdigbygget EXE kan installasjonsprogrammet også få en eksplisitt filsti:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\install.ps1 -ExePath "C:\path\to\vynpanel-bridge.exe"
```

Fortsett med brannmur og testing som beskrevet ovenfor, men bruk `scripts`-mappen i kildekoden.

## 2. ESP32 firmware

### A. Installer Arduino IDE og biblioteker

Installer [Arduino IDE 2](https://www.arduino.cc/en/software). Under File → Preferences → Additional boards manager URLs, legg til:

```text
https://espressif.github.io/arduino-esp32/package_esp32_index.json
```

Installer **esp32 by Espressif Systems** i Boards Manager. Følgende versjoner er oppgitt i prosjektets opprinnelige CI-oppsett:

| Bibliotek / komponent | Utvikler | CI-versjon |
|---|---|---|
| esp32 | Espressif Systems | 3.2.0 |
| TFT_eSPI | Bodmer | 2.5.43 |
| WebSockets | Markus Sattler | 2.6.1 |
| ArduinoJson | Benoit Blanchon | 7.3.1 |

Installer bibliotekene via Library Manager. **WebSockets_Generic er ikke en erstatning for WebSockets by Markus Sattler.** WiFi og Preferences følger ESP32-kjernen. Ingen LVGL eller SD-kort er nødvendig.

Hvis COM-porten mangler, kontroller USB-datakabel og Device Manager. Installer riktig USB-driver fra produsenten (CH340/CH341 eller CP210x, avhengig av kortet) bare dersom den mangler.

### B. Konfigurer TFT_eSPI

Behold et allerede fungerende TFT_eSPI-oppsett dersom det passer kortet. Ellers:

1. Finn Sketchbook location i File → Preferences (vanligvis `Documents\Arduino`).
2. Åpne `libraries\TFT_eSPI` og ta backup av `User_Setup.h`.
3. Kopier prosjektets `firmware\User_Setup.h` til bibliotekmappen.
4. Kontroller at `User_Setup_Select.h` inkluderer `User_Setup.h` og ikke en annen setup-fil.

Inkludert oppsett: ST7796, 320×480 native, landskap via `setRotation(1)`, SPI MOSI 13, MISO 12, CLK 14, CS 15, DC 2, baklys 27 og touch CS 33. Dette er den delte SPI-varianten. Andre revisjoner kan ha ulik pinneplassering eller separat touch-buss. Bibliotekoppdateringer kan overskrive oppsettet.

### C. Legg inn Wi-Fi og token

Åpne kildekodens `firmware\VynPanel`. Kopier `Config.example.h` til **`Config.h`** i samme mappe. Behold eksempelfilen uendret.

```cpp
#define WIFI_SSID "YOUR_WIFI"
#define WIFI_PASSWORD "YOUR_PASSWORD"
#define BRIDGE_HOST "192.168.1.100"
#define BRIDGE_PORT 8765
#define BRIDGE_TOKEN "TOKEN_FROM_INSTALLER"
```

Erstatt eksempelverdiene med dine egne. Finn PC-ens IPv4-adresse med:

```powershell
ipconfig
```

Velg adressen under det aktive fysiske Wi-Fi- eller Ethernet-kortet, ikke localhost, VPN, WSL eller Hyper-V. DHCP-reservasjon på ruteren kan holde adressen stabil. ESP32 bruker 2,4 GHz Wi-Fi; PC-en kan bruke Ethernet eller 5 GHz på samme LAN.

Behold `TIME_ZONE` for norsk tid og automatisk sommertid, eller tilpass den til ditt område. Firmware kan motta klokketid fra PC-en hvis NTP er utilgjengelig. Behold normalt `FORCE_TOUCH_CALIBRATION` på `0`.

**Ikke publiser `Config.h`.**

## 3. Upload and test

1. Åpne `VynPanel.ino` i Arduino IDE. Velg Tools → Board → ESP32 Arduino → **ESP32 Dev Module**, ikke S3. Bruk 4 MB flash, PSRAM Disabled og standard partition (eventuelt Huge APP hvis programmet ikke får plass). Upload speed: 115200 eller 460800.
2. Velg riktig COM-port, trykk Verify (✓) og deretter Upload (→). Hold BOOT under tilkoblingsfasen hvis automatisk reset feiler.
3. Gjennomfør touchkalibreringen når den vises. Kalibreringsdata lagres i intern flash, uten SD-kort.
4. Music vises ved oppstart. Start Spotify på PC-en og kontroller sang, artist, cover, avspillingsstatus og klokke. Test forrige, play/pause og neste. Se etter jevn fade ved minuttskifte.
5. **Swipe opp** for å åpne appmenyen. Trykk på ønsket app. **Swipe ned** for å returnere til Music. Test kalkulator, klokke, nedtelling, stoppeklokke og lysstyrke. Det er ikke lenger nødvendig å holde fingeren i tre sekunder.
6. Test om Bridge starter automatisk etter omstart og innlogging i Windows. Se Task Manager → Details → `vynpanel-bridge.exe`. Dette er et eget kontrollpunkt før release.

Hvis touch ikke reagerer etter en oppdatering, sett `FORCE_TOUCH_CALIBRATION` til `1` i `Config.h`, last opp og kalibrer. Endre deretter tilbake til `0` og last opp igjen. Se [feilsøking](TROUBLESHOOTING.md).

## 4. Administrer Bridge

Fra Windows-pakkens `scripts`-mappe (vanlig PowerShell):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\stop.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\start.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\test-bridge.ps1
```

Avinstaller ved behov:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\uninstall.ps1
```

Avinstallering stopper programmet og fjerner autostart. Legg til `-RemoveFiles` for å fjerne installasjonsmappen og token. Fjern brannmurregelen i administrator-PowerShell dersom du ikke lenger bruker programmet:

```powershell
Remove-NetFirewallRule -Name VynPanel-Private-LAN
```

Konfigurasjon: `%LOCALAPPDATA%\VynPanel\bridge.json`. Stopp Bridge før redigering. Ved behov for ny token, generer en tilfeldig verdi:

```powershell
[Guid]::NewGuid().ToString('N') + [Guid]::NewGuid().ToString('N')
```

Oppdater token både i `bridge.json` og lokal `Config.h`, start Bridge og last opp firmware på nytt. Ikke del verdien. Endres porten, må også firmware og brannmur oppdateres.

## 5. Måle ressursbruk

Bruk Task Manager → Details for CPU, Memory (active private working set) og eventuelt GPU. Mål etter 60 sekunder i ro, under låtbytte og ved coveroverføring. Ressursbruk er ikke dokumentert med målinger ennå. Ingen tray-GUI er inkludert i v0.1.0; bruk skriptene.
