# A tiny test server for GMAsio's HTML5 build (Windows PowerShell, no other software).
#   -Mode files: serves -Root at http://localhost:<Port>/ and appends every POST /log body to -Log.
#   -Mode echo:  a WebSocket echo server at ws://localhost:<Port>/ (text stays text, binary stays binary).
# run_web.ps1 starts one of each and stops them when the test ends.
param(
    [ValidateSet('files', 'echo')][string]$Mode = 'files',
    [int]$Port = 8765,
    [string]$Root = '.',
    [string]$Log = 'web_log.txt'
)
$ErrorActionPreference = 'Continue'
$listener = New-Object System.Net.HttpListener
$listener.Prefixes.Add("http://localhost:$Port/")
$listener.Start()

if ($Mode -eq 'echo') {
    while ($listener.IsListening) {
        $ctx = $listener.GetContext()
        if (-not $ctx.Request.IsWebSocketRequest) { $ctx.Response.StatusCode = 426; $ctx.Response.Close(); continue }
        try { $ws = $ctx.AcceptWebSocketAsync([NullString]::Value).Result.WebSocket } catch { $ctx.Response.StatusCode = 500; $ctx.Response.Close(); continue }  # [NullString]: PowerShell passes $null as ""
        $buf = New-Object byte[] 65536
        $msg = New-Object System.IO.MemoryStream
        try {
            while ($ws.State -eq 'Open') {
                $seg = New-Object System.ArraySegment[byte] -ArgumentList (, $buf)
                $r = $ws.ReceiveAsync($seg, [Threading.CancellationToken]::None).Result
                if ($r.MessageType -eq 'Close') {
                    $ws.CloseAsync('NormalClosure', 'bye', [Threading.CancellationToken]::None).Wait()
                    break
                }
                $msg.Write($buf, 0, $r.Count)
                if ($r.EndOfMessage) {
                    $out = New-Object System.ArraySegment[byte] -ArgumentList (, $msg.ToArray())
                    $ws.SendAsync($out, $r.MessageType, $true, [Threading.CancellationToken]::None).Wait()
                    $msg.SetLength(0)
                }
            }
        } catch { }
        try { $ws.Dispose() } catch { }
    }
    return
}

$types = @{ '.html' = 'text/html'; '.js' = 'application/javascript'; '.png' = 'image/png'; '.jpg' = 'image/jpeg';
            '.json' = 'application/json'; '.wasm' = 'application/wasm'; '.ogg' = 'audio/ogg'; '.mp3' = 'audio/mpeg';
            '.css' = 'text/css'; '.ico' = 'image/x-icon'; '.txt' = 'text/plain' }
$rootFull = (Resolve-Path $Root).Path
while ($listener.IsListening) {
    $ctx = $listener.GetContext()
    $req = $ctx.Request; $res = $ctx.Response
    try {
        if ($req.HttpMethod -eq 'POST' -and $req.Url.AbsolutePath -eq '/log') {
            $body = (New-Object System.IO.StreamReader($req.InputStream, [Text.Encoding]::UTF8)).ReadToEnd()
            Add-Content -Path $Log -Value $body -Encoding utf8
            $res.StatusCode = 204
        } else {
            $rel = [Uri]::UnescapeDataString($req.Url.AbsolutePath.TrimStart('/'))
            if ($rel -eq '') { $rel = 'index.html' }
            $path = [IO.Path]::GetFullPath((Join-Path $rootFull $rel))
            if ($path.StartsWith($rootFull) -and (Test-Path $path -PathType Leaf)) {
                $bytes = [IO.File]::ReadAllBytes($path)
                $ext = [IO.Path]::GetExtension($path).ToLower()
                $res.ContentType = $(if ($types.ContainsKey($ext)) { $types[$ext] } else { 'application/octet-stream' })
                $res.OutputStream.Write($bytes, 0, $bytes.Length)
            } else { $res.StatusCode = 404 }
        }
    } catch { $res.StatusCode = 500 }
    try { $res.Close() } catch { }
}
