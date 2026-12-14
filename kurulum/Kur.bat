@echo off
chcp 65001 >nul
setlocal
title TR yamaları - Kurulum (BioShock Remastered)
rem ==========================================================================================================
rem  TR YAMALARI - ORTAK KURULUM (BioShock Remastered). Düz yazıdır: Not Defteri ile açıp okuyabilirsin.
rem  Bütün TR paketlerinin klasöründe (TR_Altyazi TR_Dublaj TR_Mod) AYNI dosyadır; hangisinden çalıştırırsan aynı işi yapar.
rem  1. Oyunun klasöründe bu paket klasörlerinden hangileri varsa onları bulur. Mod, dublaj olmadan kurulmaz.
rem  2. Önce yalnız DENETLER: oyunun dosyaları beklendiği gibi değilse hiçbir dosyayı değiştirmeden durur.
rem  3. Klasörü silinmiş paketin dosyalarını asıllarına döndürür. Tek paketi kaldırmak: klasörünü sil, kalan
rem     paketin Kur.bat'ını çalıştır.
rem  4. Oyunun asıl dosyalarını "TR_yedek" klasörüne alır, sonra paketlerin dosyalarını koyar. Zaten kurulu olan
rem     paketin yerindeki dosyalarına dokunmaz: dublaj kuruluyken mod eklenirse yalnız mod kurulur.
rem  Hepsini kaldırmak için Kaldir.bat; ya da Steam: Özellikler, Yüklü dosyalar, dosya bütünlüğünü doğrula.
rem ==========================================================================================================
for %%I in ("%~dp0.") do set "BEN=%%~nxI"
for %%I in ("%~dp0..") do set "KOK=%%~fI"
set "YEDEK=%KOK%\TR_yedek"
set "GECICI=%~dp0_yedek_listesi.tmp"
echo TR yamaları - kurulum (BioShock Remastered)
echo.
set "TANINDI="
for %%N in (TR_Altyazi TR_Dublaj TR_Mod) do if /i "%%N"=="%BEN%" set "TANINDI=1"
if not defined TANINDI goto :ad_degismis
if not exist "%KOK%\ContentBaked\pc\" goto :yanlis_yer
tasklist /FI "IMAGENAME eq BioshockHD.exe" /NH 2>nul | find /I "BioshockHD.exe" >nul
if not errorlevel 1 goto :oyun_acik
rem paketleri bul; her paketin dosyalarını TRL_ ile başlayan değişkenlerle işaretle (sahipsiz dosya araması için)
set "PAKETLER="
for %%N in (TR_Altyazi TR_Dublaj TR_Mod) do if exist "%KOK%\%%N\liste.txt" call :bul %%N
set "HATA=0"
set "YEDEKSIZ=0"
set "UYARI=0"
rem her paketin sürüm bilgisi: S_ sürüm, O_ oyun sürümü, K_ ortak ekran kuşağı
for %%N in (%PAKETLER%) do call :oku_bilgi %%N
rem bağımlılık: bir paketin gerektirdiği paket (mod için dublaj) oyunun klasöründe ve yeterince yeni olmalı
for %%N in (%PAKETLER%) do call :gerek_denetle %%N
if "%HATA%"=="1" goto :son_hata
rem sürüm uyarıları: farklı oyun sürümleri için yapılmış paketler, eski ortak ekranlar
set "ILK_P="
set "KMAX="
set "PMAX="
set "KESKI=0"
rem oyunun kendi sürümü (oyunda "Game version" diye görünen): Build\Final\Version.ini ChangeNumber
set "OYUN_SURUM="
if exist "%KOK%\Build\Final\Version.ini" for /f "usebackq tokens=2 delims==" %%V in (`findstr /b /c:"ChangeNumber=" "%KOK%\Build\Final\Version.ini"`) do set "OYUN_SURUM=v1.0.%%V"
for %%N in (%PAKETLER%) do call :surum_karsilastir %%N
for %%N in (%PAKETLER%) do call :kusak_uyar %%N
rem 1. tur: yalnız denetim, hiçbir dosya değişmez
for %%N in (%PAKETLER%) do call :denetle_paket %%N
if "%HATA%"=="1" goto :uymuyor
rem 2. tur: klasörü silinmiş paketlerin dosyaları asılına döner, "kurulu" kayıtları silinir
if exist "%YEDEK%\" call :sahipsiz_geri_al
if "%HATA%"=="1" goto :yarim
for %%N in (TR_Altyazi TR_Dublaj TR_Mod) do if not exist "%KOK%\%%N\liste.txt" if exist "%YEDEK%\_kurulu\%%N.txt" del /f /q "%YEDEK%\_kurulu\%%N.txt"
rem 3. tur: asılları yedekle, paketlerin dosyalarını koy
for %%N in (%PAKETLER%) do call :kur_paket %%N
rem ortak ekranlarda en yeni kuşak kazanır: eski paket sonra kurulduysa en yeninin dosyaları yeniden konur
if "%KESKI%"=="1" call :kur_paket %PMAX%
if "%HATA%"=="1" goto :yarim
echo.
echo KURULDU:
for %%N in (%PAKETLER%) do call :bilgi %%N
echo.
echo Şimdi Steam'de oyunun dilini seç: Kütüphane ^> BioShock: Legacy Sürümü ^> sağ tık ^> Özellikler ^> Dil
echo Birden çok paket kurduysan hangisiyle oynayacaksan onun dilini seç.
if "%UYARI%"=="1" echo YUKARIDAKİ UYARILARA BAK: eski paketin yenisini depodan indir: github.com/tolga636/bioshock-1-tr
if "%YEDEKSIZ%"=="1" echo NOT: bazı dosyalar zaten TR hâliyle duruyordu, daha önce elle kopyalanmış; asılları yedeklenemedi. Kaldırırken Steam'de dosya bütünlüğünü doğrula.
echo Asıl dosyaların yedeği "TR_yedek" klasöründe; silme. Hepsini kaldırmak için Kaldir.bat.
goto :son

:bul
set "PAKETLER=%PAKETLER% %1"
for /f "usebackq eol=# tokens=1 delims=|" %%A in ("%KOK%\%1\liste.txt") do set "TRL_%%A=1"
exit /b 0

:oku_bilgi
set "S_%1="
set "O_%1="
set "K_%1="
for /f "usebackq tokens=1,2 delims= " %%X in ("%KOK%\%1\liste.txt") do if "%%X"=="#surum" set "S_%1=%%Y"
for /f "usebackq tokens=1,2 delims= " %%X in ("%KOK%\%1\liste.txt") do if "%%X"=="#oyun" set "O_%1=%%Y"
for /f "usebackq tokens=1,2 delims= " %%X in ("%KOK%\%1\liste.txt") do if "%%X"=="#ortak" set "K_%1=%%Y"
exit /b 0

:gerek_denetle
for /f "usebackq tokens=1-3 delims= " %%X in ("%KOK%\%1\liste.txt") do if "%%X"=="#gerekir" call :gerek %1 %%Y %%Z
exit /b 0
:gerek
rem %1 paketi %2 paketini en az %3 sürümüyle ister
if not exist "%KOK%\%2\liste.txt" goto :gerek_yok
call set "GS=%%S_%2%%"
call :sayi %GS% GS_SAYI
call :sayi %3 EN_AZ_SAYI
if %GS_SAYI% GEQ %EN_AZ_SAYI% exit /b 0
echo KURULMADI: %1 için %2 en az %3 sürümü olmalı, oyunun klasöründeki %GS%. %2 eski: yenisini depodan indir: github.com/tolga636/bioshock-1-tr
set "HATA=1"
exit /b 0
:gerek_yok
echo KURULMADI: %1 için önce %2 paketi gerekir, ama %2 klasörü oyunun klasöründe yok.
echo %2 paketini indirip oyunun klasörüne koy, ya da %1 klasörünü sil; sonra yeniden çalıştır.
set "HATA=1"
exit /b 0

:surum_karsilastir
rem paketler aynı oyun sürümü için mi yapılmış; ortak ekranların en yeni kuşağı hangi pakette
call set "O=%%O_%1%%"
call set "K=%%K_%1%%"
if not defined K goto :sk_oyun
if not defined KMAX goto :sk_yeni_kusak
if %K% GTR %KMAX% goto :sk_yeni_kusak
goto :sk_oyun
:sk_yeni_kusak
set "KMAX=%K%"
set "PMAX=%1"
:sk_oyun
if not defined O exit /b 0
if not defined OYUN_SURUM goto :sk_paketler
if "%O%"=="%OYUN_SURUM%" goto :sk_paketler
echo UYARI: %1 oyunun %O% sürümü için yapılmış; senin oyunun %OYUN_SURUM%. Oyununa uyan paketi depodan indir.
set "UYARI=1"
:sk_paketler
if not defined ILK_P goto :sk_ilk
if "%O%"=="%ILK_O%" exit /b 0
echo UYARI: %1 oyunun %O% sürümü için, %ILK_P% ise %ILK_O% için yapılmış. Paketlerden biri eski.
set "UYARI=1"
exit /b 0
:sk_ilk
set "ILK_P=%1"
set "ILK_O=%O%"
exit /b 0

:kusak_uyar
rem ortak menü ekranları en yeni kuşaktan eski olan paket: uyar; kurulum sırasında o sonra geliyorsa en yeni yeniden konur
call set "K=%%K_%1%%"
if not defined K exit /b 0
if %K% GEQ %KMAX% exit /b 0
call echo UYARI: %1 %%S_%1%% eski: ortak menü ekranları %PMAX%'ınkinden eski. %PMAX%'ın ekranları kullanılacak.
set "UYARI=1"
set "KESKI=1"
exit /b 0

:sayi
rem a.b.c sürümünü karşılaştırılabilir sayıya çevirir: %1 sürüm, %2 sonucun yazılacağı değişken
set "SY=0"
for /f "tokens=1-3 delims=." %%a in ("%~1") do set /a SY=%%a*1000000+%%b*1000+%%c
set "%2=%SY%"
exit /b 0

:denetle_paket
set "P=%1"
for /f "usebackq eol=# tokens=1-4 delims=|" %%A in ("%KOK%\%P%\liste.txt") do call :denetle "%%A" "%%B" "%%C" "%%D"
exit /b 0

:denetle
rem bir dosya: oyundaki hâli asıl mı, yedeği alınmış mı (bizim kurduğumuz), yoksa yabancı mı?
set "H=%KOK%\%~1"
set "Y=%YEDEK%\%~1"
if not exist "%KOK%\%P%\dosyalar\%~1" goto :d_paket_eksik
call :boy "%H%"
if "%~4"=="ekle" goto :d_ekle
if not exist "%H%" goto :d_yok
if "%BOY%"=="%~2" exit /b 0
if exist "%Y%" exit /b 0
if "%BOY%"=="%~3" goto :d_yedeksiz
echo UYMUYOR [%P%]: %~1 - oyundaki boy %BOY%, beklenen %~2
set "HATA=1"
exit /b 0
:d_ekle
if not exist "%H%" exit /b 0
if exist "%Y%.TR_eklendi" exit /b 0
if "%BOY%"=="%~3" goto :d_yedeksiz
echo OYUNDA BAŞKA BİR DOSYA VAR [%P%]: %~1 - bizim değil, üstüne yazılmaz
set "HATA=1"
exit /b 0
:d_yedeksiz
set "YEDEKSIZ=1"
exit /b 0
:d_yok
echo OYUNDA YOK [%P%]: %~1
set "HATA=1"
exit /b 0
:d_paket_eksik
echo PAKETTE EKSİK [%P%]: %~1 - zip dosyasını yeniden çıkar
set "HATA=1"
exit /b 0

:sahipsiz_geri_al
rem yedekteki her dosya: bulunan paketlerin hiçbiri onu yazmıyorsa (paketin klasörü silinmiş) asılını geri koy
dir /s /b /a-d "%YEDEK%" > "%GECICI%" 2>nul
for /f "usebackq delims=" %%F in ("%GECICI%") do call :sahipsiz "%%F"
del /f /q "%GECICI%" >nul 2>nul
exit /b 0

:sahipsiz
set "TAM=%~1"
call set "R=%%TAM:%YEDEK%\=%%"
if /i "%R:~0,8%"=="_kurulu\" exit /b 0
set "EK="
if /i "%R:~-11%"==".TR_eklendi" set "EK=1"
if defined EK set "R=%R:~0,-11%"
if defined TRL_%R% exit /b 0
if defined EK goto :s_ekli
copy /y /b "%TAM%" "%KOK%\%R%" >nul
if errorlevel 1 goto :s_hata
del /f /q "%TAM%"
echo   asılına döndü: %R%
exit /b 0
:s_ekli
if exist "%KOK%\%R%" del /f /q "%KOK%\%R%"
if exist "%KOK%\%R%" goto :s_hata
del /f /q "%TAM%"
echo   kaldırıldı: %R%
exit /b 0
:s_hata
echo   YAPILAMADI: %R%
set "HATA=1"
exit /b 0

:kur_paket
rem paket daha önce bu listeyle kurulduysa (kayıt aynı) yerindeki dosyaları atlanır, yalnız eksik/değişmiş olan konur
set "P=%1"
set "ADET=0"
set "ATLANAN=0"
set "KURULU="
if exist "%YEDEK%\_kurulu\%P%.txt" fc /b "%YEDEK%\_kurulu\%P%.txt" "%KOK%\%P%\liste.txt" >nul 2>nul && set "KURULU=1"
for /f "usebackq eol=# tokens=1-4 delims=|" %%A in ("%KOK%\%P%\liste.txt") do call :kur "%%A" "%%B" "%%C" "%%D"
if not exist "%YEDEK%\_kurulu\" mkdir "%YEDEK%\_kurulu"
copy /y /b "%KOK%\%P%\liste.txt" "%YEDEK%\_kurulu\%P%.txt" >nul
if "%ADET%"=="0" echo   %P%: zaten kuruluydu, dokunulmadı
if not "%ADET%"=="0" echo   %P%: %ADET% dosya kondu, %ATLANAN% dosya zaten yerindeydi
exit /b 0

:kur
set "H=%KOK%\%~1"
set "Y=%YEDEK%\%~1"
for %%Z in ("%Y%") do if not exist "%%~dpZ" mkdir "%%~dpZ"
call :boy "%H%"
if defined KURULU if "%BOY%"=="%~3" goto :k_atla
if "%~4"=="ekle" goto :k_ekle
if exist "%Y%" goto :k_koy
if not "%BOY%"=="%~2" goto :k_koy
copy /y /b "%H%" "%Y%" >nul
if not exist "%Y%" goto :k_hata
goto :k_koy
:k_ekle
if exist "%Y%.TR_eklendi" goto :k_koy
if exist "%H%" goto :k_koy
type nul > "%Y%.TR_eklendi"
if not exist "%Y%.TR_eklendi" goto :k_hata
:k_koy
for %%Z in ("%H%") do if not exist "%%~dpZ" mkdir "%%~dpZ"
copy /y /b "%KOK%\%P%\dosyalar\%~1" "%H%" >nul
call :boy "%H%"
if not "%BOY%"=="%~3" goto :k_hata
set /a ADET+=1
exit /b 0
:k_atla
set /a ATLANAN+=1
exit /b 0
:k_hata
echo   YAPILAMADI [%P%]: %~1
set "HATA=1"
exit /b 0

:bilgi
for /f "usebackq tokens=1,* delims= " %%X in ("%KOK%\%1\liste.txt") do if "%%X"=="#bilgi" echo   %%Y
exit /b 0

:boy
set "BOY="
if exist "%~1" set "BOY=%~z1"
exit /b 0

:ad_degismis
echo Bu klasörün adı "%BEN%"; şunlardan biri olmalı: TR_Altyazi TR_Dublaj TR_Mod
echo Zip'ten çıkan klasörün adını değiştirme; zip'i yeniden çıkar.
goto :son_hata
:yanlis_yer
echo "%BEN%" klasörü oyunun klasöründe değil.
echo "%BEN%" klasörünü, içinde "Build" ve "ContentBaked" bulunan oyun klasörüne koy, sonra yeniden çalıştır.
goto :son_hata
:oyun_acik
echo Oyun açık. Oyunu kapatıp yeniden çalıştır.
goto :son_hata
:uymuyor
echo.
echo KURULMADI, hiçbir dosya değişmedi. İki olası neden:
echo  1. Oyun sürümün bu paketlerin yapıldığı sürüm değil. Uyumlu paket tablosu: github.com/tolga636/bioshock-1-tr
echo  2. Bir TR paketi daha önce elle kopyalanmış. Steam'de dosya bütünlüğünü doğrula, sonra Kur.bat'ı yeniden
echo     çalıştır: oyunun klasöründeki bütün TR paketlerini yeniden kurar.
goto :son_hata
:yarim
echo.
echo KURULUM YARIM KALDI. Kaldir.bat ile geri al ya da Steam'de dosya bütünlüğünü doğrula, sonra yeniden dene.
goto :son_hata
:son_hata
if not defined TD_SESSIZ pause
exit /b 1
:son
if not defined TD_SESSIZ pause
exit /b 0
