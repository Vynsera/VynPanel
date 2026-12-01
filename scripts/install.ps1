
[CmdletBinding()]
param(
    [string]$ExePath,
    [switch]$NoStart
)

$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$dest = Join-Path $env:LOCALAPPDATA 'VynPanel'
$exe = Join-Path $dest 'vynpanel-bridge.exe'
$taskName = 'VynPanel Bridge'

if (-not $ExePath) {
    $ExePath = Join-Path $root 'bridge\target\release\vynpanel-bridge.exe'

    if (-not (Test-Path $ExePath)) {
        if (-not (Get-Command cargo -ErrorAction SilentlyContinue)) {
            throw 'Install Rust first: winget install Rustlang.Rustup. Reopen PowerShell.'
        }

        Push-Location (Join-Path $root 'bridge')

        try {
            cargo build --release

            if ($LASTEXITCODE -ne 0) {
                throw 'Rust build failed.'
            }
        }
        finally {
            Pop-Location
        }
    }
}

$ExePath = (Resolve-Path $ExePath).Path

New-Item -ItemType Directory -Force -Path $dest | Out-Null

# Stop existing scheduled task before updating
$existingTask = Get-ScheduledTask -TaskName $taskName -ErrorAction SilentlyContinue

if ($existingTask -and $existingTask.State -eq 'Running') {
    Stop-ScheduledTask -TaskName $taskName
}

# Stop existing bridge process
Get-Process vynpanel-bridge -ErrorAction SilentlyContinue |
    Where-Object { $_.Path -eq $exe } |
    Stop-Process -Force

if ($ExePath -ne $exe) {
    Copy-Item $ExePath $exe -Force
}

# Preserve existing configuration and pairing token
$config = Join-Path $dest 'bridge.json'

if (-not (Test-Path $config)) {
    $token = [Guid]::NewGuid().ToString('N') +
             [Guid]::NewGuid().ToString('N')

    $json = @{
        bind = '0.0.0.0'
        port = 8765
        token = $token
        source_match = 'spotify'
    } | ConvertTo-Json

    [IO.File]::WriteAllText(
        $config,
        $json,
        (New-Object Text.UTF8Encoding($false))
    )
}

$cfg = Get-Content $config -Raw | ConvertFrom-Json

# Configure automatic startup with Task Scheduler
$user = [System.Security.Principal.WindowsIdentity]::GetCurrent().Name

$action = New-ScheduledTaskAction `
    -Execute $exe `
    -WorkingDirectory $dest

$trigger = New-ScheduledTaskTrigger -AtLogOn -User $user
$trigger.Delay = 'PT30S'

$principal = New-ScheduledTaskPrincipal `
    -UserId $user `
    -LogonType Interactive `
    -RunLevel Limited

$settings = New-ScheduledTaskSettingsSet `
    -StartWhenAvailable `
    -ExecutionTimeLimit ([TimeSpan]::Zero) `
    -RestartCount 3 `
    -RestartInterval (New-TimeSpan -Minutes 1) `
    -MultipleInstances IgnoreNew `
    -AllowStartIfOnBatteries `
    -DontStopIfGoingOnBatteries

Register-ScheduledTask `
    -TaskName $taskName `
    -Action $action `
    -Trigger $trigger `
    -Principal $principal `
    -Settings $settings `
    -Description 'VynPanel background media bridge' `
    -Force | Out-Null

# Remove legacy Startup shortcut
$startup = [Environment]::GetFolderPath('Startup')
$shortcut = Join-Path $startup 'VynPanel Bridge.lnk'

if (Test-Path $shortcut) {
    Remove-Item $shortcut -Force
}

# Start bridge
if (-not $NoStart) {
    Start-ScheduledTask -TaskName $taskName
}

Write-Host ''
Write-Host 'VynPanel Bridge installed successfully!' -ForegroundColor Green
Write-Host "Installed: $dest"
Write-Host 'Automatic startup: Enabled'
Write-Host 'Startup delay: 30 seconds'
Write-Host 'Automatic restart on failure: Enabled'
Write-Host "Configuration: $config"
Write-Host "Port: $($cfg.port)"
Write-Host ''
Write-Host 'Possible PC IPv4 addresses:'

Get-NetIPAddress -AddressFamily IPv4 |
    Where-Object {
        $_.IPAddress -notmatch '^(127\.|169\.254\.)'
    } |
    Format-Table InterfaceAlias,IPAddress -AutoSize

Write-Host 'Copy your LAN IP and private token into firmware/VynPanel/Config.h.'
Write-Host 'The private token is stored in bridge.json. Do not share it.'
Write-Host 'Run scripts/firewall.ps1 in elevated PowerShell to permit private-LAN access.'
