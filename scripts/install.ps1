[CmdletBinding()]
param([string]$ExePath, [switch]$NoStart)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$dest = Join-Path $env:LOCALAPPDATA 'VynPanel'
$exe = Join-Path $dest 'vynpanel-bridge.exe'
if (-not $ExePath) {
    $ExePath = Join-Path $root 'bridge\target\release\vynpanel-bridge.exe'
    if (-not (Test-Path $ExePath)) {
        if (-not (Get-Command cargo -ErrorAction SilentlyContinue)) { throw 'Install Rust first: winget install Rustlang.Rustup. Reopen PowerShell.' }
        Push-Location (Join-Path $root 'bridge')
        try { cargo build --release; if ($LASTEXITCODE -ne 0) { throw 'Rust build failed.' } } finally { Pop-Location }
    }
}
$ExePath = (Resolve-Path $ExePath).Path
New-Item -ItemType Directory -Force -Path $dest | Out-Null
Get-Process vynpanel-bridge -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $exe } | Stop-Process -Force
if ($ExePath -ne $exe) { Copy-Item $ExePath $exe -Force }
$config = Join-Path $dest 'bridge.json'
if (-not (Test-Path $config)) {
    $token = [Guid]::NewGuid().ToString('N') + [Guid]::NewGuid().ToString('N')
    $json = @{bind='0.0.0.0';port=8765;token=$token;source_match='spotify'} | ConvertTo-Json
    [IO.File]::WriteAllText($config,$json,(New-Object Text.UTF8Encoding($false)))
}
$cfg = Get-Content $config -Raw | ConvertFrom-Json
$startup = [Environment]::GetFolderPath('Startup')
$wsh = New-Object -ComObject WScript.Shell
$link = $wsh.CreateShortcut((Join-Path $startup 'VynPanel Bridge.lnk'))
$link.TargetPath=$exe; $link.WorkingDirectory=$dest; $link.Description='VynPanel background bridge'; $link.Save()
if (-not $NoStart) { Start-Process -FilePath $exe -WorkingDirectory $dest }
Write-Host "Installed: $dest" -ForegroundColor Green
Write-Host "Bridge token (keep private): $($cfg.token)"
Write-Host "Port: $($cfg.port)"
Write-Host 'Possible PC IPv4 addresses:'
Get-NetIPAddress -AddressFamily IPv4 | Where-Object { $_.IPAddress -notmatch '^(127\.|169\.254\.)' } | Format-Table InterfaceAlias,IPAddress -AutoSize
Write-Host 'Copy your actual LAN IP and token into firmware/VynPanel/Config.h.'
Write-Host 'Run scripts/firewall.ps1 in elevated PowerShell to permit private-LAN access.'
