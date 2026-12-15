# Local-only radar: real match data, visible on this machine and nowhere else.
#
# No tunnel, no port forwarding, nothing published. The server binds to
# 127.0.0.1, which the operating system will not route off this machine -- not
# to the local network, not to the internet, regardless of router or firewall
# configuration. Nothing to remember to close afterwards.
#
# Start order matters only for tidiness; each piece waits for the others.
#
#   1. server.js         receives snapshots, serves the page   (this PC)
#   2. radar-host.exe    shared memory -> server               (this PC)
#   3. browser           127.0.0.1:8080
#
# CS2 must be running with the DLL injected and `misc -> web radar` on, or
# radar-host will sit at "DLL bekleniyor".

$ErrorActionPreference = 'Stop'
Set-Location -Path $PSScriptRoot

$port = 8080
$token = 'yerel'          # local only, so this is a formality rather than a secret

$server = $null
$host_ = $null

function Stop-All {
    foreach ($p in @($script:server, $script:host_)) {
        if ($p -and -not $p.HasExited) {
            try { Stop-Process -Id $p.Id -Force -ErrorAction Stop } catch {}
        }
    }
    Write-Host ''
    Write-Host 'kapatildi.' -ForegroundColor Green
}

$null = Register-EngineEvent -SourceIdentifier PowerShell.Exiting -Action { Stop-All }

try {
    if (-not (Get-Command node -ErrorAction SilentlyContinue)) {
        Write-Host 'Node.js kurulu degil: https://nodejs.org (LTS surumu)' -ForegroundColor Red
        exit 1
    }

    if (-not (Test-Path 'radar-host.exe')) {
        Write-Host 'radar-host.exe bulunamadi.' -ForegroundColor Red
        exit 1
    }

    # Written every run so the two halves cannot drift apart -- a token mismatch
    # is otherwise a silent 403 with a radar that simply never fills in.
    @"
; yerel mod -- bu dosya radar-yerel.ps1 tarafindan yazilir
host=127.0.0.1
port=$port
https=0
token=$token
interval_ms=100
"@ | Set-Content -Path 'radar-host.ini' -Encoding ASCII

    # A previous run that was killed rather than closed still holds the port,
    # and node's failure mode for that is an unhandled EADDRINUSE that kills the
    # launch outright. Clearing the port first makes a second start behave like
    # a first one.
    #
    # Matched by who owns the port rather than by process name: killing every
    # node on the machine would take unrelated work down with it.
    $stale = Get-NetTCPConnection -State Listen -LocalPort $port -ErrorAction SilentlyContinue
    foreach ($conn in $stale) {
        $owner = Get-Process -Id $conn.OwningProcess -ErrorAction SilentlyContinue
        if ($owner) {
            Write-Host "eski surec kapatiliyor: $($owner.ProcessName) PID $($owner.Id)" -ForegroundColor DarkYellow
            Stop-Process -Id $owner.Id -Force -ErrorAction SilentlyContinue
        }
    }

    # radar-host holds no port, so it has to be matched by name -- but it is our
    # own executable, so there is nothing else it could be.
    Get-Process radar-host -ErrorAction SilentlyContinue | ForEach-Object {
        Write-Host "eski radar-host kapatiliyor: PID $($_.Id)" -ForegroundColor DarkYellow
        Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue
    }

    if ($stale) { Start-Sleep -Milliseconds 600 }

    $env:HOST = '127.0.0.1'
    $env:PORT = "$port"
    $env:FEED_TOKEN = $token

    $server = Start-Process node -ArgumentList 'server.js' -NoNewWindow -PassThru
    Start-Sleep -Milliseconds 800

    if ($server.HasExited) {
        Write-Host 'sunucu baslamadi (port dolu olabilir).' -ForegroundColor Red
        exit 1
    }

    $host_ = Start-Process '.\radar-host.exe' -NoNewWindow -PassThru

    Write-Host ''
    Write-Host '  YEREL RADAR CALISIYOR' -ForegroundColor Green
    Write-Host '  http://127.0.0.1:8080' -ForegroundColor Cyan
    Write-Host ''
    Write-Host '  sadece bu bilgisayardan gorulebilir -- disariya hicbir sey acilmadi' -ForegroundColor DarkGray
    Write-Host ''
    Write-Host '  CS2 acik + DLL enjekte + menude "misc -> web radar" acik olmali' -ForegroundColor DarkGray
    Write-Host '  kapatmak icin Ctrl+C (ya da bu pencereyi kapat)' -ForegroundColor DarkGray
    Write-Host ''

    Start-Process "http://127.0.0.1:$port"

    while (-not $server.HasExited) {
        if ($host_ -and $host_.HasExited) {
            Write-Host 'radar-host kapandi, yeniden baslatiliyor...' -ForegroundColor Yellow
            $host_ = Start-Process '.\radar-host.exe' -NoNewWindow -PassThru
        }
        Start-Sleep -Seconds 1
    }
}
finally {
    Stop-All
}
