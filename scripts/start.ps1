$exe = Join-Path $env:LOCALAPPDATA 'VynPanel\vynpanel-bridge.exe'
if (-not (Test-Path $exe)) { throw 'Run install.ps1 first.' }
if (-not (Get-Process vynpanel-bridge -ErrorAction SilentlyContinue | Where-Object {$_.Path -eq $exe})) { Start-Process -FilePath $exe }
