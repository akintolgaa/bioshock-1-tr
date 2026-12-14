@echo off
chcp 65001 >nul
setlocal
title Türkçe Dublaj - Kaldırma (BioShock Remastered)
set "BURASI=%~dp0"
set "KOK=%~dp0.."
set "YEDEK=%~dp0..\TurkceDublaj_yedek"
echo Türkçe Dublaj - kaldırma (BioShock Remastered)
echo.
if not exist "%KOK%\ContentBaked\pc\" goto :yanlis_yer
if not exist "%YEDEK%\" goto :yedek_yok
tasklist /FI "IMAGENAME eq BioshockHD.exe" /NH 2>nul | find /I "BioshockHD.exe" >nul
if not errorlevel 1 goto :oyun_acik
set "HATA=0"
for /f "usebackq eol=# tokens=1-4 delims=|" %%A in ("%BURASI%liste.txt") do call :geri "%%A"
if "%HATA%"=="1" goto :yarim
rd /s /q "%YEDEK%"
echo.
echo KALDIRILDI: asıl dosyalar geri kondu. Steam'den oyunun dilini eski haline alabilirsin.
goto :son

:geri
set "H=%KOK%\%~1"
set "Y=%YEDEK%\%~1"
if not exist "%Y%" exit /b 0
copy /y /b "%Y%" "%H%" >nul
if errorlevel 1 goto :g_hata
echo   geri kondu: %~1
exit /b 0
:g_hata
echo   YAPILAMADI: %~1
set "HATA=1"
exit /b 0

:yanlis_yer
echo Bu klasör oyunun ana klasöründe değil.
goto :son_hata
:yedek_yok
echo Yedek klasörü yok (TurkceDublaj_yedek). Steam ^> BioShock Remastered ^> Özellikler ^> Yüklü dosyalar ^> "dosya bütünlüğünü doğrula" asılları geri getirir.
goto :son_hata
:oyun_acik
echo Oyun açık. Oyunu kapatıp yeniden çalıştır.
goto :son_hata
:yarim
echo.
echo Bazı dosyalar geri konamadı; yedek klasörü silinmedi. Steam: dosya bütünlüğünü doğrula.
goto :son_hata
:son_hata
if not defined TD_SESSIZ pause
exit /b 1
:son
if not defined TD_SESSIZ pause
exit /b 0
