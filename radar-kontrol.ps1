# Checks that nothing from the radar is still running or listening, and can
# close whatever is.
#
# Run this whenever you are unsure. It answers three separate questions that are
# easy to confuse:
#
#   1. Is a process still alive?          (node / cloudflared / radar-host)
#   2. Is anything listening on 8080, and on which address?
#   3. Did anything get installed that would come back after a reboot?
#
# The third is the one that actually matters for "will this still be open
# tomorrow", and it is the one people never check.

$ErrorActionPreference = 'SilentlyContinue'

Write-Host ''
Write-Host '=== 1. CALISAN SURECLER ===' -ForegroundColor Cyan

$found = @()
foreach ($name in @('node', 'cloudflared', 'radar-host')) {
    $procs = Get-Process $name -ErrorAction SilentlyContinue
    foreach ($p in $procs) {
        $found += $p
        Write-Host ("  CALISIYOR  {0,-14} PID {1}" -f $p.ProcessName, $p.Id) -ForegroundColor Yellow
    }
}
if ($found.Count -eq 0) {
    Write-Host '  temiz -- hicbiri calismiyor' -ForegroundColor Green
}

Write-Host ''
Write-Host '=== 2. DINLENEN PORT (8080) ===' -ForegroundColor Cyan

# The address matters as much as the port: 127.0.0.1 is reachable only from this
# machine, 0.0.0.0 is reachable from the network.
$listen = Get-NetTCPConnection -State Listen -LocalPort 8080 -ErrorAction SilentlyContinue
if ($listen) {
    foreach ($l in $listen) {
        $exposed = $l.LocalAddress -notin @('127.0.0.1', '::1')
        $color = if ($exposed) { 'Red' } else { 'Yellow' }
        $note = if ($exposed) { '  <-- AGA ACIK' } else { '  (sadece bu makine)' }
        Write-Host ("  {0}:{1}{2}" -f $l.LocalAddress, $l.LocalPort, $note) -ForegroundColor $color
    }
}
else {
    Write-Host '  temiz -- 8080 dinlenmiyor' -ForegroundColor Green
}

Write-Host ''
Write-Host '=== 3. KALICI KURULUM (yeniden baslatinca geri gelir mi) ===' -ForegroundColor Cyan

$persist = $false

$svc = Get-Service -Name 'cloudflared*' -ErrorAction SilentlyContinue
if ($svc) {
    $persist = $true
    foreach ($s in $svc) {
        Write-Host ("  SERVIS: {0} ({1}, baslangic: {2})" -f $s.Name, $s.Status, $s.StartType) -ForegroundColor Red
    }
    Write-Host '  -> kaldirmak icin:  cloudflared service uninstall' -ForegroundColor DarkGray
}

$runKeys = @(
    'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run',
    'HKLM:\Software\Microsoft\Windows\CurrentVersion\Run'
)
foreach ($key in $runKeys) {
    $item = Get-ItemProperty -Path $key -ErrorAction SilentlyContinue
    if ($item) {
        foreach ($prop in $item.PSObject.Properties) {
            if ($prop.Value -is [string] -and $prop.Value -match 'cloudflared|radar-host|server\.js') {
                $persist = $true
                Write-Host ("  BASLANGIC: {0} = {1}" -f $prop.Name, $prop.Value) -ForegroundColor Red
            }
        }
    }
}

if (-not $persist) {
    Write-Host '  temiz -- kalici hicbir sey yok, yeniden baslatinca geri gelmez' -ForegroundColor Green
}

Write-Host ''

if ($found.Count -gt 0) {
    $answer = Read-Host 'Calisan surecleri simdi kapatayim mi? (e/h)'
    if ($answer -eq 'e') {
        foreach ($p in $found) {
            Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
            Write-Host ("  kapatildi: {0} PID {1}" -f $p.ProcessName, $p.Id) -ForegroundColor Green
        }
    }
}

Write-Host ''
