$exe = Join-Path $env:LOCALAPPDATA 'VynPanel\vynpanel-bridge.exe'
Get-Process vynpanel-bridge -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $exe } | Stop-Process -Force
