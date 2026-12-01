param([switch]$RemoveFiles)
& (Join-Path $PSScriptRoot 'stop.ps1')
Remove-Item (Join-Path ([Environment]::GetFolderPath('Startup')) 'VynPanel Bridge.lnk') -ErrorAction SilentlyContinue
if ($RemoveFiles) { Remove-Item (Join-Path $env:LOCALAPPDATA 'VynPanel') -Recurse -Force -ErrorAction SilentlyContinue }
Write-Host 'Autostart removed. To remove the firewall rule, run in elevated PowerShell:'
Write-Host 'Remove-NetFirewallRule -Name VynPanel-Private-LAN'
