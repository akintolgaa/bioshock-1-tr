@echo off
chcp 65001 >nul
setlocal
title TR yamaları - Kaldırma (BioShock Remastered)
rem ==========================================================================================================
rem  TR YAMALARI - ORTAK KALDIRMA (BioShock Remastered). Düz yazıdır: Not Defteri ile açıp okuyabilirsin.
rem  Kur.bat'ın kurduğu BÜTÜN TR paketlerini kaldırır: "TR_yedek" klasöründeki asıl dosyaları geri koyar, bizim
rem  eklediğimiz dosyaları (mod) siler, sonra yedek klasörünü siler. Paket klasörlerine dokunmaz.
rem  Yalnız bir paketi kaldırmak için Kaldir.bat değil: o paketin klasörünü sil, kalan paketin Kur.bat'ını çalıştır.
rem ==========================================================================================================
for %%I in ("%~dp0..") do set "KOK=%%~fI"
set "YEDEK=%KOK%\TR_yedek"
set "GECICI=%~dp0_yedek_listesi.tmp"
echo TR yamaları - kaldırma (BioShock Remastered)
echo.
if not exist "%KOK%\ContentBaked\pc\" goto :yanlis_yer
if not exist "%YEDEK%\" goto :yedek_yok
"%SystemRoot%\System32\tasklist.exe" /FI "IMAGENAME eq BioshockHD.exe" /NH 2>nul | "%SystemRoot%\System32\find.exe" /I "BioshockHD.exe" >nul
if not errorlevel 1 goto :oyun_acik
set "HATA=0"
dir /s /b /a-d "%YEDEK%" > "%GECICI%" 2>nul
rem liste yazılamadıysa (disk dolu, yazma engeli) hiçbir dosya geri konmaz: yedek SİLİNMEDEN durulur
if not exist "%GECICI%" goto :liste_yok
for %%Z in ("%GECICI%") do if %%~zZ EQU 0 goto :liste_yok
for /f "usebackq delims=" %%F in ("%GECICI%") do call :geri "%%F"
del /f /q "%GECICI%" >nul 2>nul
if "%HATA%"=="1" goto :yarim
rd /s /q "%YEDEK%"
echo.
echo KALDIRILDI: oyunun asıl dosyaları geri kondu. Steam'den oyunun dilini eski hâline alabilirsin.
goto :son

:geri
rem yedekteki bir dosya: asıl dosyaysa geri koy, "biz ekledik" işaretiyse oyundaki dosyayı sil, kurulu kaydını atla
set "TAM=%~1"
call set "R=%%TAM:%YEDEK%\=%%"
if /i "%R:~0,8%"=="_kurulu\" exit /b 0
rem oyunun kullanıcı ayarı yedeği (_dil_kullanici\): oyun klasörünün dışındaki yerine geri konur
if /i "%R:~0,15%"=="_dil_kullanici\" goto :g_kullanici
rem dil ayarı yedeği (_dil\): asıl dil ayarı dosyası yerine geri konur
if /i "%R:~0,5%"=="_dil\" set "R=%R:~5%"
if /i "%R:~-11%"==".TR_eklendi" goto :g_ekli
copy /y /b "%TAM%" "%KOK%\%R%" >nul
if errorlevel 1 goto :g_hata
exit /b 0
:g_kullanici
if /i "%R%"=="_dil_kullanici\yol.txt" exit /b 0
set "HEDEF="
set /p HEDEF=<"%YEDEK%\_dil_kullanici\yol.txt"
if not defined HEDEF goto :g_hata
copy /y /b "%TAM%" "%HEDEF%" >nul
if errorlevel 1 goto :g_hata
exit /b 0
:g_ekli
set "R=%R:~0,-11%"
if exist "%KOK%\%R%" del /f /q "%KOK%\%R%"
if exist "%KOK%\%R%" goto :g_hata
exit /b 0
:g_hata
echo   YAPILAMADI: %R%
set "HATA=1"
exit /b 0

:yanlis_yer
echo Bu klasör oyunun klasöründe değil.
goto :son_hata
:liste_yok
del /f /q "%GECICI%" >nul 2>nul
echo KALDIRILAMADI: yedek listesi çıkarılamadı (disk dolu ya da oyun klasörüne yazma izni yok) ya da yedek klasörü boş.
echo Yedekler yerinde, hiçbir şey silinmedi. Yer açıp yeniden dene.
goto :son_hata
:yedek_yok
echo Yedek klasörü yok: Kur.bat ile kurulmuş paket yok. Elle kurduysan Steam ^> BioShock: Legacy Sürümü ^> Özellikler ^> Yüklü dosyalar ^> "dosya bütünlüğünü doğrula" asılları geri getirir.
goto :son_hata
:oyun_acik
echo Oyun açık. Oyunu kapatıp yeniden çalıştır.
goto :son_hata
:yarim
echo.
echo Bazı dosyalar geri konamadı; yedek klasörü silinmedi. Steam'de dosya bütünlüğünü doğrula.
goto :son_hata
:son_hata
if not defined TD_SESSIZ pause
exit /b 1
:son
if not defined TD_SESSIZ pause
exit /b 0
