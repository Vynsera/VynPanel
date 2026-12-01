# Publish on GitHub

The archive is a source repository, not a compiled release. No repository has been created or uploaded for you.

## Method 1: GitHub website

1. Extract the ZIP. Visit https://github.com/new and name your repository `VynPanel`.
2. Set visibility (Private while testing or Public if you want to share it). Do not initialize with a README if you will push from Git.
3. Upload the **contents** of the extracted project folder. Ensure the hidden `.github` and `.gitignore` files are included. Never upload `Config.h`, bridge.json, tokens, logs or build output. Git command line below is more reliable for hidden files.
4. Commit, then open Actions → Build checks. Run workflow if it hasn't run. Download the Windows artifact after a successful build. The ESP32 workflow checks compilation with placeholders, not your actual Wi-Fi credentials.

## Method 2: Git command line (recommended)

Install [Git for Windows](https://git-scm.com/download/win), then open PowerShell in project root. Create an empty GitHub repo first. The remote below is for the Vynsera account; change it if using a different account:

```powershell
git init
git add .
git status
git commit -m "Initial VynPanel development preview"
git branch -M main
git remote add origin https://github.com/Vynsera/VynPanel.git
git push -u origin main
```

If Git asks for identity, set `git config user.name "Your Name"` and `git config user.email "Your GitHub email"` in this repo. Use Git Credential Manager sign-in if prompted. Check `git status` before committing; `.gitignore` excludes private configs but does not protect secrets already committed. Do not force-push an existing repo without reviewing it.

After your first successful `cargo build`, commit `bridge/Cargo.lock` for reproducible builds. The archive does not contain a generated lockfile because Cargo was unavailable where this project was prepared. Consider pinning toolchain and libraries once CI and hardware pass.

## Suggested repository description

A minimalist ESP32-powered desktop companion featuring media controls, built-in utilities and a lightweight Rust backend.

Suggested topics: `esp32`, `rust`, `spotify`, `arduino`, `tft-espi`, `windows`, `websocket`.

## First release

Only after successful build and physical testing, create a GitHub release tagged `v0.1.0`. Attach the Windows executable, install scripts and source archive if desired. Do not upload a firmware binary containing real Wi-Fi credentials or token. Include known hardware compatibility and measured performance in release notes.
