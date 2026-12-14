@echo off
chcp 65001 >nul
setlocal
title Türkçe Dublaj - Kurulum (BioShock Remastered)
set "BURASI=%~dp0"
set "KOK=%~dp0.."
set "DOSYA=%~dp0dosyalar"
set "YEDEK=%~dp0..\TurkceDublaj_yedek"
echo Türkçe Dublaj - BioShock Remastered
echo.
if not exist "%KOK%\ContentBaked\pc\" goto :yanlis_yer
if not exist "%BURASI%liste.txt" goto :eksik_paket
tasklist /FI "IMAGENAME eq BioshockHD.exe" /NH 2>nul | find /I "BioshockHD.exe" >nul
if not errorlevel 1 goto :oyun_acik
set "HATA=0"
rem 1. tur: yalniz denetim, hicbir dosya degismez
for /f "usebackq eol=# tokens=1-4 delims=|" %%A in ("%BURASI%liste.txt") do call :denetle "%%A" "%%B" "%%C" "%%D"
if "%HATA%"=="1" goto :uymuyor
rem 2. tur: asillari yedekle, Turkce dosyalari koy
for /f "usebackq eol=# tokens=1-4 delims=|" %%A in ("%BURASI%liste.txt") do call :kur "%%A" "%%B" "%%C" "%%D"
if "%HATA%"=="1" goto :yarim
echo.
echo KURULDU.
echo Şimdi oyunun dilini değiştir:
echo   Steam ^> Kütüphane ^> BioShock Remastered ^> Özellikler ^> Dil ^> paketin OKU.txt dosyasında yazan dil
echo Asıl dosyaların yedeği "TurkceDublaj_yedek" klasöründe; silme. Kaldırmak için Kaldir.bat.
goto :son

:denetle
set "H=%KOK%\%~1"
set "Y=%YEDEK%\%~1"
if "%~4"=="sil" exit /b 0
if not exist "%DOSYA%\%~1" goto :d_paket_eksik
if not exist "%H%" goto :d_yok
set "BOY="
for %%Z in ("%H%") do set "BOY=%%~zZ"
if "%BOY%"=="%~3" exit /b 0
if "%BOY%"=="%~2" exit /b 0
if exist "%Y%" exit /b 0
echo UYMUYOR: %~1  (boy %BOY%, beklenen %~2)
set "HATA=1"
exit /b 0
:d_yok
echo OYUNDA YOK: %~1
set "HATA=1"
exit /b 0
:d_paket_eksik
echo PAKETTE EKSİK: %~1
set "HATA=1"
exit /b 0

:kur
set "H=%KOK%\%~1"
set "Y=%YEDEK%\%~1"
for %%Z in ("%Y%") do if not exist "%%~dpZ" mkdir "%%~dpZ"
if "%~4"=="sil" goto :k_sil
set "BOY="
for %%Z in ("%H%") do set "BOY=%%~zZ"
if exist "%Y%" goto :k_koy
if not "%BOY%"=="%~2" goto :k_koy
copy /y /b "%H%" "%Y%" >nul
if not exist "%Y%" goto :k_hata
:k_koy
copy /y /b "%DOSYA%\%~1" "%H%" >nul
set "BOY="
for %%Z in ("%H%") do set "BOY=%%~zZ"
if not "%BOY%"=="%~3" goto :k_hata
echo   tamam: %~1
exit /b 0
:k_sil
if not exist "%H%" exit /b 0
if exist "%Y%" del /f /q "%H%"
if not exist "%Y%" move /y "%H%" "%Y%" >nul
if exist "%H%" goto :k_hata
echo   kaldırıldı: %~1
exit /b 0
:k_hata
echo   YAPILAMADI: %~1
set "HATA=1"
exit /b 0

:yanlis_yer
echo Bu klasör oyunun ana klasöründe değil.
echo "TurkceDublaj" klasörünü, içinde "ContentBaked" ve "Build" bulunan oyun klasörüne çıkar, sonra yeniden çalıştır.
goto :son_hata
:eksik_paket
echo Paket eksik çıkarılmış (liste.txt yok). Zip dosyasını yeniden çıkar.
goto :son_hata
:oyun_acik
echo Oyun açık. Oyunu kapatıp yeniden çalıştır.
goto :son_hata
:uymuyor
echo.
echo KURULMADI, hiçbir dosya değişmedi.
echo Oyun sürümün bu pakete uymuyor olabilir. Kanaldaki rehber videosunun altında oyun sürümüne göre paket listesi var.
goto :son_hata
:yarim
echo.
echo KURULUM YARIM KALDI. Kaldir.bat ile geri al (ya da Steam: dosya bütünlüğünü doğrula), sonra yeniden dene.
goto :son_hata
:son_hata
if not defined TD_SESSIZ pause
exit /b 1
:son
if not defined TD_SESSIZ pause
exit /b 0
