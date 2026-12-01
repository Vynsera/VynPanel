# Test a running bridge using the built-in .NET WebSocket client (no Python).
param([string]$HostName='127.0.0.1',[string]$Token,[int]$Port=8765,[ValidateSet('','previous','toggle','next')][string]$Command='')
$ErrorActionPreference='Stop'
if (-not $Token) { $cfg=Get-Content (Join-Path $env:LOCALAPPDATA 'VynPanel\bridge.json') -Raw | ConvertFrom-Json; $Token=$cfg.token;$Port=$cfg.port }
$socket=New-Object System.Net.WebSockets.ClientWebSocket
$cts=New-Object System.Threading.CancellationTokenSource
$cts.CancelAfter(8000)
try {
    $uri=[Uri]("ws://{0}:{1}/deck/{2}" -f $HostName,$Port,$Token)
    $socket.ConnectAsync($uri,$cts.Token).GetAwaiter().GetResult()
    $buffer=New-Object byte[] 4096
    $segment=[ArraySegment[byte]]::new($buffer)
    $ms=New-Object IO.MemoryStream
    do { $r=$socket.ReceiveAsync($segment,$cts.Token).GetAwaiter().GetResult(); if ($r.MessageType -ne [Net.WebSockets.WebSocketMessageType]::Text) { throw 'Expected status message' }; $ms.Write($buffer,0,$r.Count) } while(-not $r.EndOfMessage)
    $msg=[Text.Encoding]::UTF8.GetString($ms.ToArray()); $msg | ConvertFrom-Json | ConvertTo-Json -Depth 5
    if ($Command) { $bytes=[Text.Encoding]::UTF8.GetBytes($Command);$socket.SendAsync([ArraySegment[byte]]::new($bytes),[Net.WebSockets.WebSocketMessageType]::Text,$true,$cts.Token).GetAwaiter().GetResult();Start-Sleep -Milliseconds 1000; Write-Host 'Command sent; confirm Spotify responded.' }
} finally { $socket.Dispose();$cts.Dispose() }
