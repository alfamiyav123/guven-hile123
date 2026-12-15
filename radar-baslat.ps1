# Starts the radar server and a temporary tunnel, and guarantees both die with
# this window.
#
# The worry this answers: "I opened something, will it stay open after I reboot?"
# Neither piece installs anything -- no service, no startup entry, no firewall
# rule, no router change. They are two ordinary processes. But a process can
# outlive the window that started it if it is left orphaned, so this script
# tracks both by PID and kills them on every exit path, including Ctrl+C and the
# window being closed.
#
# Never run `cloudflared service install`. That is the one command that would
# make a tunnel persist across reboots; this script deliberately uses the
# temporary `--url` form instead.

$ErrorActionPreference = 'Stop'
Set-Location -Path $PSScriptRoot

$token = $env:FEED_TOKEN
if ([string]::IsNullOrWhiteSpace($token)) {
    # A fresh token per session means a link that leaked from an earlier one is
    # already dead, without anything to remember to rotate.
    $token = -join ((48..57) + (97..122) | Get-Random -Count 24 | ForEach-Object { [char]$_ })
}

$node = $null
$tunnel = $null

function Stop-All {
    foreach ($p in @($script:node, $script:tunnel)) {
        if ($p -and -not $p.HasExited) {
            try { Stop-Process -Id $p.Id -Force -ErrorAction Stop } catch {}
        }
    }

    # Anything the launcher started but lost track of -- an earlier run that was
    # killed rather than closed, for instance.
    Get-Process cloudflared -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue

    Write-Host ''
    Write-Host 'kapatildi. hicbir sey acik kalmadi.' -ForegroundColor Green
}

# Covers Ctrl+C and the window being closed, not just a clean fall-through.
$null = Register-EngineEvent -SourceIdentifier PowerShell.Exiting -Action { Stop-All }

try {
    if (-not (Get-Command node -ErrorAction SilentlyContinue)) {
        Write-Host 'Node.js kurulu degil: https://nodejs.org (LTS)' -ForegroundColor Red
        exit 1
    }

    Write-Host "feed token: $token" -ForegroundColor Cyan
    Write-Host 'bu token radar-host.ini icindekiyle ayni olmali' -ForegroundColor DarkGray
    Write-Host ''

    $env:FEED_TOKEN = $token
    $env:HOST = '127.0.0.1'   # loopback only; the tunnel reaches it from here

    $node = Start-Process node -ArgumentList 'server.js' -NoNewWindow -PassThru
    Start-Sleep -Milliseconds 700

    if ($node.HasExited) {
        Write-Host 'sunucu baslamadi.' -ForegroundColor Red
        exit 1
    }

    Write-Host 'sunucu calisiyor: http://127.0.0.1:8080' -ForegroundColor Green

    if (-not (Get-Command cloudflared -ErrorAction SilentlyContinue)) {
        Write-Host ''
        Write-Host 'cloudflared yok, sadece yerel calisiyor.' -ForegroundColor Yellow
        Write-Host 'kurmak icin: winget install --id Cloudflare.cloudflared' -ForegroundColor DarkGray
    }
    else {
        Write-Host 'tunel aciliyor...' -ForegroundColor DarkGray

        $log = Join-Path $env:TEMP 'ytpavlov-tunnel.log'
        Remove-Item $log -ErrorAction SilentlyContinue

        # --url is the temporary form: the address dies with the process. The
        # named/service form would survive reboots, which is exactly what we do
        # not want here.
        $tunnel = Start-Process cloudflared `
            -ArgumentList 'tunnel', '--url', 'http://127.0.0.1:8080' `
            -NoNewWindow -PassThru -RedirectStandardError $log

        $url = $null
        foreach ($i in 1..40) {
            Start-Sleep -Milliseconds 500
            if (Test-Path $log) {
                $hit = Select-String -Path $log -Pattern 'https://[a-z0-9-]+\.trycloudflare\.com' -ErrorAction SilentlyContinue |
                       Select-Object -First 1
                if ($hit) { $url = $hit.Matches[0].Value; break }
            }
        }

        Write-Host ''
        if ($url) {
            Write-Host "  PAYLASILACAK LINK:  $url" -ForegroundColor Green
        }
        else {
            Write-Host "  tunel adresi okunamadi, log: $log" -ForegroundColor Yellow
        }
    }

    Write-Host ''
    Write-Host 'Kapatmak icin bu pencerede Ctrl+C.' -ForegroundColor DarkGray
    Write-Host 'Pencereyi kapatmak da yeter -- ikisi birden kapanir.' -ForegroundColor DarkGray
    Write-Host ''

    # Waiting here rather than returning keeps this script as the owner of both
    # processes, so the cleanup above always has something to clean up.
    while (-not $node.HasExited) {
        if ($tunnel -and $tunnel.HasExited) {
            Write-Host 'tunel dustu, link artik calismiyor.' -ForegroundColor Yellow
            $tunnel = $null
        }
        Start-Sleep -Seconds 1
    }
}
finally {
    Stop-All
}
