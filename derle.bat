@echo off
rem radar-host.exe derler. Tek kaynak dosya, tek bagimlilik (winhttp).
rem
rem DLL ile ayni anda derlenmeli: paylasimli bellek yapisi iki tarafta ayri
rem tanimli (radar_host.cpp icindeki "must match" blogu). Biri degisip oteki
rem degismezse k_version uyusmazligi konsola yazar -- ama isim uyusmazligi
rem SESSIZDIR, bir kez bir oturuma mal oldu.

setlocal
cd /d "%~dp0"

call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 (
    echo vcvars64 bulunamadi -- Visual Studio 2022 Community kurulu mu?
    exit /b 1
)

rem Calisan bir kopya kendi .exe'sini kilitler; LNK1104 genelde bu demektir.
taskkill /F /IM radar-host.exe >nul 2>&1

cl /nologo /std:c++20 /EHsc /O2 /W3 /DNDEBUG ^
   radar_host.cpp /Fe:radar-host.exe /Fo:radar-host.obj ^
   /link /SUBSYSTEM:CONSOLE

if errorlevel 1 (
    echo.
    echo DERLEME BASARISIZ
    exit /b 1
)

del /q radar-host.obj >nul 2>&1
echo.
echo radar-host.exe hazir.
