@echo off
rem Yerel web radar -- cift tikla calisir.
rem
rem Pencereyi kapatinca sunucu ve kopru birlikte kapanir; arkada calisan bir
rem sey kalmaz. Disariya hicbir sey acilmaz: sunucu 127.0.0.1'e bagli, o adres
rem bu makinenin disina yonlendirilmez.
rem
rem Once CS2 acik + DLL enjekte + menude "misc -> camera -> web radar" acik
rem olmali. Degilse radar-host "DLL bekleniyor" der ve bekler; tusu actigin an
rem kendiliginden baglanir.

title YTPAVLOV - yerel radar
cd /d "%~dp0"

powershell -NoProfile -ExecutionPolicy Bypass -File "radar-yerel.ps1"

rem Script kendi temizligini yapiyor; bu satir sadece pencere hemen kapanip
rem hata mesaji kaybolmasin diye.
echo.
pause
