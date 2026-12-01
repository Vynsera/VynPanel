# Publishing VynPanel on GitHub

VynPanel v0.1.0 is the first working version. This guide covers maintaining the existing repository, checking builds and publishing releases. Keep the repository private until the release checklist is complete.

## Update the existing repository using GitHub

1. Open the repository and select the `main` branch.
2. Open `firmware/VynPanel/VynPanel.ino` and use the edit button to replace it with the tested firmware, or upload that single file to the same directory.
3. Review the diff and commit the change with a descriptive message, such as `Implement swipe gestures for touch navigation`.
4. Update `README.md` and the relevant files in `docs/` when behavior or installation changes.
5. Open Actions → Build checks and verify that the workflow for the latest commit succeeds.

Never upload `Config.h`, `bridge.json`, tokens, logs, or binaries containing credentials. The `.gitignore` rules exclude local configuration files from normal Git staging, but do not prevent manual uploads or remove secrets already committed.

## Git command line (existing repository)

Install [Git for Windows](https://git-scm.com/download/win). Clone into a new directory if you currently have only a downloaded ZIP:

```powershell
git clone https://github.com/Vynsera/VynPanel.git
cd VynPanel
```

Copy the tested firmware and updated documentation into the clone, without copying local credentials. In an existing clean clone, pull the latest changes before editing.

```powershell
git status
git diff
git add firmware/VynPanel/VynPanel.ino README.md docs/
git diff --cached
git commit -m "Update firmware and documentation for v0.1.0"
git push origin main
```

If Git requests identity, set `git config user.name "Your Name"` and `git config user.email "Your GitHub email"` in the clone. Sign in via Git Credential Manager if prompted. Do not force-push over existing work.

## Build checks and artifacts

Open Actions → Build checks and select the run corresponding to the release commit. A successful Windows build can provide the `VynPanelBridge-Windows-x64` artifact. Download it and verify that its `bridge` and `scripts` directories are present. See [INSTALL.md](INSTALL.md) for the tested installation procedure.

The ESP32 compilation check uses placeholder configuration rather than your real credentials. A successful CI run does not replace hardware testing.

For reproducible builds, commit `bridge/Cargo.lock` if generated and not already tracked. Consider pinning the toolchain and library versions after verifying CI and hardware compatibility.

## First release: v0.1.0

Before publishing:

- [ ] Confirm the latest build checks are successful.
- [ ] Confirm that Bridge installation, firewall setup and the WebSocket test work.
- [ ] Test firmware on the ESP32-3248S035R, including swipe up/down, tapping, media controls and calibration.
- [ ] Test Windows autostart after logging in.
- [ ] Review the documentation and known limitations.
- [ ] Review tracked files and commit history for private credentials. Rotate any exposed secrets before publishing.

On GitHub, open **Releases → Draft a new release** (or **Create a new release**). Create the tag `v0.1.0` from the tested commit on `main`, use the title `VynPanel v0.1.0 – Initial working version`, and write release notes describing the features, tested hardware and limitations. Attach the downloaded Windows artifact ZIP, including its scripts. GitHub automatically provides source-code archives for the tag.

Never attach an ESP32 binary compiled with real Wi-Fi credentials or a real pairing token. Users must build firmware with their own `Config.h`.

Publish the release when the checklist is complete. If you want the project to be public, review repository contents and history before changing visibility under **Settings → General → Danger Zone → Change repository visibility**. GitHub Actions artifacts may expire; release assets provide a persistent download while the release exists.

## Future releases

Use a new version tag for subsequent changes. Keep the first working release intact. Examples: v0.1.1 for fixes, v0.2.0 for new functionality, and v1.0.0 for a stable milestone.

## Repository description and topics

A minimalist ESP32-powered desktop companion featuring media controls, built-in utilities and a lightweight Rust backend.

Suggested topics: `esp32`, `rust`, `spotify`, `arduino`, `tft-espi`, `windows`, `websocket`.
