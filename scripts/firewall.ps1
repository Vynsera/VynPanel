# Run as administrator under the same Windows account used to install the bridge.
# Allows the bridge only on Private profile and only from LocalSubnet.
# Optional: use -EspAddress 192.168.1.50 to restrict it further.
param([string]$EspAddress = 'LocalSubnet')
$ErrorActionPreference='Stop'
$principal = New-Object Security.Principal.WindowsPrincipal([Security.Principal.WindowsIdentity]::GetCurrent())
if (-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) { throw 'Open PowerShell as Administrator.' }
$dest=Join-Path $env:LOCALAPPDATA 'VynPanel'
$exe=Join-Path $dest 'vynpanel-bridge.exe'
if (-not (Test-Path $exe)) { throw 'Run install.ps1 as your normal user first.' }
$cfg=Get-Content (Join-Path $dest 'bridge.json') -Raw | ConvertFrom-Json
$name='VynPanel-Private-LAN'
Get-NetFirewallRule -Name $name -ErrorAction SilentlyContinue | Remove-NetFirewallRule
New-NetFirewallRule -Name $name -DisplayName 'VynPanel (Private LAN)' -Direction Inbound -Action Allow -Protocol TCP -LocalPort $cfg.port -Program $exe -Profile Private -RemoteAddress $EspAddress | Out-Null
Write-Host 'Private LAN firewall rule created.'
