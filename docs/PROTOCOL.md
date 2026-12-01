# Protocol v1

Transport: plain WebSocket at `ws://<pc-ip>:8765/deck/<pairing-token>`. Private LAN only. A random 64-character token is generated locally by the installer. The bridge rejects browser Origin headers and mismatched paths. No internet port forwarding.

On connect, and whenever the cached status changes (plus heartbeat every ~20 seconds), bridge sends a UTF-8 text frame:

```json
{"type":"status","epoch":1780000000,"media":{"connected":true,"title":"Example track","artist":"Example artist","album":"Example album","playing":true,"position_ms":102000,"duration_ms":257000,"cover_id":1,"has_cover":true}}
```

- `epoch`: current UTC Unix seconds on the PC, used for initial ESP32 clock sync.
- `connected`: matching Windows media session available, not Wi-Fi status.
- `position_ms`, `duration_ms`: relative to reported start; duration 0 = unavailable. Device interpolates position with `millis()` while playing. Actual Spotify timeline accuracy is provider-dependent.
- `cover_id`: per-bridge-process monotonically wrapping generation. The client resets its cached cover ID on reconnect. When art changes, bridge sends status first, then RGB565 binary chunks.
- `has_cover`: whether the bridge has artwork. If false, use placeholder.

Cover: 148×148 pixels, RGB565 little-endian, row-major, exactly 43,808 bytes. Each binary frame contains a 4-byte little-endian offset then at most 2,048 bytes. Client accepts contiguous chunks only; displays image after all bytes received. A new connection gets the full art again. No JPEG decoder required for Spotify cover.

Client commands are text frames containing exactly `previous`, `toggle`, `next`. The server uses the matching Spotify media session only. No explicit command ACK; state refresh reflects Spotify's accepted change. No arbitrary OS commands. A bounded channel limits command backlog. Up to four simultaneous connections. Maximum incoming frame/message 1 KiB; a three-second handshake/write timeout protects slow clients. WebSocket ping/pong is used for liveness.

Implementation: Windows media worker subscribes to session list, metadata, playback and timeline events; it also refreshes every five seconds to recover missed events. Network threads wait up to 250 ms between reads; snapshot data are shared with a mutex. Cover decoding/resizing only occurs on changed track or missing art retry. Progress and minute animations are local to the ESP32. No full-screen frame buffer and no repeated screen clear in music mode.

## Firmware navigation

In v0.1.0, swipe up opens the application menu and swipe down returns to Music. Navigation, touch calibration and built-in utilities are handled locally on the ESP32. These gestures do not introduce new WebSocket commands or change the protocol version.
