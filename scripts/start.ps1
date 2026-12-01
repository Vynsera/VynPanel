
$ErrorActionPreference = 'Stop'

$taskName = 'VynPanel Bridge'
$folder = Join-Path $env:LOCALAPPDATA 'VynPanel'
$exe = Join-Path $folder 'vynpanel-bridge.exe'

if (-not (Test-Path $exe)) {
    throw 'VynPanel Bridge is not installed. Run install.ps1 first.'
}

$task = Get-ScheduledTask -TaskName $taskName -ErrorAction SilentlyContinue

if (-not $task) {
    throw 'Scheduled task not found. Run install.ps1 first.'
}

if ($task.State -eq 'Running') {
    Write-Host 'VynPanel Bridge is already running.' -ForegroundColor Yellow
}
else {
    Start-ScheduledTask -TaskName $taskName
    Write-Host 'VynPanel Bridge start requested.' -ForegroundColor Green
}
