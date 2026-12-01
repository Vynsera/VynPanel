# Spotify integration / API

## Method A (implemented): Windows GSMTC

**No Spotify Developer account, Client ID, client secret or OAuth token is required for VynPanel v0.1.0.**

The bridge reads `Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager`. It chooses sessions whose source app ID includes `spotify` (case insensitive), reads metadata, timeline, playback state and thumbnail, and issues commands to that session. This is a native Windows API, not Spotify's cloud API.

Open and play music in Spotify Desktop on the Windows PC. The media session must be exposed by Spotify and Windows. This design controls playback on the Windows PC; it is not guaranteed to see Spotify playing on a phone, TV, speaker or browser. Album art, duration and timeline depend on what the media session reports.

To verify the integration, open PowerShell in the Windows bridge package's `scripts` directory:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\start.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\test-bridge.ps1
```

Play a song first. A successful status response with `media.connected = true` confirms that the bridge found a matching media session. See [INSTALL.md](INSTALL.md) and [TROUBLESHOOTING.md](TROUBLESHOOTING.md) for setup and diagnostics.

See [Microsoft GSMTC documentation](https://learn.microsoft.com/en-us/uwp/api/windows.media.control.globalsystemmediatransportcontrolssession) and [windows-rs](https://github.com/microsoft/windows-rs).

## Method B (optional future implementation): Spotify Web API

This is **not implemented in v0.1.0**. Creating a Client ID will not switch the current program to the cloud API. A future optional backend could explore Spotify Connect devices and cases where Windows metadata is insufficient.

The Spotify Web API has account, development-mode, authorization and endpoint restrictions that can change. Review current official requirements before implementing a new backend. Do not bypass restrictions or scrape private APIs.

A future native desktop integration should use Authorization Code with PKCE, not embed a client secret in the firmware. Register an eligible app and a compliant loopback redirect URI (for example `http://127.0.0.1:8888/callback`), use the exact registered URI in the OAuth flow, and request only required scopes. Potential scopes include `user-read-currently-playing`, `user-read-playback-state` and `user-modify-playback-state`, subject to current API availability.

Implement state validation, secure local token storage, token refresh, HTTP 401 and 429 handling (including Retry-After), no-content responses and unavailable-device handling. Keep credentials on the PC, not on the ESP32 or in GitHub. The bridge's WebSocket protocol could remain unchanged.

Official references:

- [Spotify Developer Dashboard](https://developer.spotify.com/dashboard)
- [Development mode migration guide](https://developer.spotify.com/documentation/web-api/tutorials/february-2026-migration-guide)
- [Authorization Code with PKCE](https://developer.spotify.com/documentation/web-api/tutorials/code-pkce-flow)
- [Redirect URI requirements](https://developer.spotify.com/documentation/web-api/concepts/redirect_uri)
- [Web API reference](https://developer.spotify.com/documentation/web-api/reference)
- [Spotify Developer Policy](https://developer.spotify.com/policy)

## Local API used by this project

See [PROTOCOL.md](PROTOCOL.md). The VynPanel pairing token is generated locally by the installer and authenticates connections to your own Bridge. It is not a Spotify access token and does not grant access to a Spotify account. Keep it private.
