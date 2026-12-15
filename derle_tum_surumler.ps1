# Yedi surumu (dll + kendi injectoru) derler ve Desktop\paylasim_surum
# altinda klasorler.
#
# Her surum ayri MSBuild yapilandirmasi ve ayri ara klasor kullanir
# (bin\intermediates\ytpavlov_*, bin\injector_intermediates\tN), yani biri
# yarida kalirsa digerlerini bozmaz.
#
# PDB uretimi kapali: PC ani kapandiginda vc143.pdb bozuluyor ve sonraki her
# derleme C1033 veriyordu.
#
# Yeni bir yapilandirmanin ILK derlemesi /t:Rebuild olmali -- yoksa pch
# olusturma adimi atlanip C1852 ("gecerli bir on derlenmis ustbilgi degil")
# aliniyor.
#
# Kullanim:
#   powershell -ExecutionPolicy Bypass -File derle_tum_surumler.ps1
#   powershell -ExecutionPolicy Bypass -File derle_tum_surumler.ps1 -Rebuild

param(
    [switch]$Rebuild,
    [string[]]$Sadece    # ornek: -Sadece Free,Katil3
)

# Script'in kendi konumundan turetiliyor. Sabit yol yazmak hem projeyi bu
# makineye baglar hem de dosyanin icinde kullanici adini tasir -- bu script
# paylasilan surumleri ureten yer, oradan sizmasi istenmez.
$root    = $PSScriptRoot
$msbuild = "C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe"
$dagitim = if ($env:YTPAVLOV_DAGITIM) { $env:YTPAVLOV_DAGITIM }
           else { Join-Path ([Environment]::GetFolderPath('Desktop')) "paylasim_surum" }
$loglar  = Join-Path $root "bin\derleme_loglari"

$surumler = @(
    @{ cfg="Free";    tier=0; boost=0; dll="ytpavlov_free.dll";    inj="ytpavlov_free_injector";    klasor="beles"   },
    @{ cfg="Booster"; tier=0; boost=1; dll="ytpavlov_booster.dll"; inj="ytpavlov_booster_injector"; klasor="booster" },
    @{ cfg="Katil1";  tier=1; boost=0; dll="ytpavlov_k1.dll";      inj="ytpavlov_k1_injector";      klasor="katil1"  },
    @{ cfg="Katil2";  tier=2; boost=0; dll="ytpavlov_k2.dll";      inj="ytpavlov_k2_injector";      klasor="katil2"  },
    @{ cfg="Katil3";  tier=3; boost=0; dll="ytpavlov_k3.dll";      inj="ytpavlov_k3_injector";      klasor="katil3"  },
    @{ cfg="Katil4";  tier=4; boost=0; dll="ytpavlov_k4.dll";      inj="ytpavlov_k4_injector";      klasor="katil4"  },
    @{ cfg="Katil5";  tier=5; boost=0; dll="ytpavlov_k5.dll";      inj="ytpavlov_k5_injector";      klasor="katil5"  },
    @{ cfg="Ship";    tier=6; boost=0; dll="ytpavlov.dll";         inj="ytpavlov_injector";         klasor="katil6"  }
)

if ($Sadece) { $surumler = $surumler | Where-Object { $Sadece -contains $_.cfg } }

New-Item -ItemType Directory -Force -Path $loglar | Out-Null
Set-Location $root

$hedefler = if ($Rebuild) { "/t:Rebuild" } else { "" }
$sonuc = @()

foreach ($s in $surumler) {
    Write-Host ""
    Write-Host ("=" * 58)
    Write-Host ("  " + $s.cfg + "  (tier " + $s.tier + ")  ->  " + $s.klasor)
    Write-Host ("=" * 58)

    # --- dll ---
    $log = Join-Path $loglar ($s.cfg + ".log")
    $args = @("ytpavlov.slnx", "/p:Configuration=$($s.cfg)", "/p:Platform=x64", "/m:1",
              "/p:DebugInformationFormat=None", "/p:GenerateDebugInformation=false",
              "/v:minimal", "/nologo")
    if ($hedefler) { $args += $hedefler }

    & $msbuild @args 2>&1 | Out-File $log -Encoding utf8
    $dllOk = ($LASTEXITCODE -eq 0) -and -not (Select-String -Path $log -Pattern "error C|error LNK|fatal")

    if (-not $dllOk) {
        Write-Host "  DLL DERLENMEDI" -ForegroundColor Red
        Select-String -Path $log -Pattern "error C|error LNK|fatal" |
            Select-Object -First 4 | ForEach-Object { Write-Host ("    " + $_.Line) }
        $sonuc += [pscustomobject]@{ surum=$s.cfg; durum="DLL HATA"; mb=0 }
        continue
    }

    # --- injector (tier'a ozel: kendi dll adini arar, banner'da surumu yazar) ---
    $ilog = Join-Path $loglar ($s.cfg + "_injector.log")
    & $msbuild "injector\injector.vcxproj" /p:Configuration=Development /p:Platform=x64 `
        /p:YtpavlovTier=$($s.tier) /p:YtpavlovBooster=$($s.boost) /p:YtpavlovInjectorName=$($s.inj) `
        /t:Rebuild /v:minimal /nologo 2>&1 | Out-File $ilog -Encoding utf8
    $injOk = ($LASTEXITCODE -eq 0) -and -not (Select-String -Path $ilog -Pattern "error C|error LNK|fatal")

    if (-not $injOk) {
        Write-Host "  INJECTOR DERLENMEDI" -ForegroundColor Red
        Select-String -Path $ilog -Pattern "error C|error LNK|fatal" |
            Select-Object -First 4 | ForEach-Object { Write-Host ("    " + $_.Line) }
        $sonuc += [pscustomobject]@{ surum=$s.cfg; durum="INJ HATA"; mb=0 }
        continue
    }

    # --- dagit ---
    $srcDll = Join-Path $root ("bin\" + $s.dll)
    $srcInj = Join-Path $root ("bin\" + $s.inj + ".exe")

    if (-not (Test-Path $srcDll) -or -not (Test-Path $srcInj)) {
        Write-Host "  CIKTI BULUNAMADI" -ForegroundColor Red
        $sonuc += [pscustomobject]@{ surum=$s.cfg; durum="CIKTI YOK"; mb=0 }
        continue
    }

    $hedef = Join-Path $dagitim $s.klasor
    New-Item -ItemType Directory -Force -Path $hedef | Out-Null

    # Dosyalar kendi adlariyla gidiyor: yedi klasorde ayni ismi kullanmak,
    # birinin yanlis surumu enjekte edip "ozellikler yok" demesinin yoludur.
    Copy-Item $srcDll (Join-Path $hedef $s.dll) -Force
    Copy-Item $srcInj $hedef -Force

    $mb = [math]::Round((Get-Item $srcDll).Length / 1MB, 2)
    Write-Host ("  OK   " + $s.dll + "  " + $mb + " MB") -ForegroundColor Green
    Write-Host ("       " + $s.inj + ".exe")
    $sonuc += [pscustomobject]@{ surum=$s.cfg; durum="OK"; mb=$mb }
}

Write-Host ""
Write-Host ("=" * 58)
Write-Host "  OZET"
Write-Host ("=" * 58)
$sonuc | ForEach-Object {
    Write-Host ("  {0,-8} {1,-10} {2}" -f $_.surum, $_.durum, $(if ($_.mb) { "$($_.mb) MB" } else { "-" }))
}

$kotu = ($sonuc | Where-Object { $_.durum -ne "OK" }).Count
Write-Host ""
if ($kotu -eq 0) {
    Write-Host ("  hepsi hazir -> " + $dagitim) -ForegroundColor Green
} else {
    Write-Host ("  " + $kotu + " surum basarisiz. Loglar: " + $loglar) -ForegroundColor Red
}
