@echo off
chcp 65001 >nul
setlocal
title TR yamaları - Kurulum (BioShock Remastered)
rem ==========================================================================================================
rem  TR YAMALARI - ORTAK KURULUM (BioShock Remastered). Düz yazıdır: Not Defteri ile açıp okuyabilirsin.
rem  Bütün TR paketlerinin klasöründe (TR_Altyazi TR_Dublaj TR_Mod) AYNI dosyadır; hangisinden çalıştırırsan aynı işi yapar.
rem  1. Oyunun klasöründe bu paket klasörlerinden hangileri varsa onları bulur. Mod, dublaj olmadan kurulmaz.
rem  2. Önce yalnız DENETLER: oyunun dosyaları beklendiği gibi değilse durur ve sorar. "Yine de kur" denirse oyunun
rem     o anki dosyaları da yedeklenir; Kaldir.bat hepsini geri koyar (repack ya da başka sürüm denemesi için).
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
set "AYAR_GECICI=%~dp0_ayar.tmp"
set "YEDEK_GECICI=%~dp0_yedek_dosyasi.tmp"
echo TR yamaları - kurulum (BioShock Remastered)
echo.
set "TANINDI="
for %%N in (TR_Altyazi TR_Dublaj TR_Mod) do if /i "%%N"=="%BEN%" set "TANINDI=1"
if not defined TANINDI goto :ad_degismis
if not exist "%KOK%\ContentBaked\pc\" goto :yanlis_yer
"%SystemRoot%\System32\tasklist.exe" /FI "IMAGENAME eq BioshockHD.exe" /NH 2>nul | "%SystemRoot%\System32\find.exe" /I "BioshockHD.exe" >nul
if not errorlevel 1 goto :oyun_acik
rem Epic kurulumu: oyun Build\Final yerine Build\FinalEpic klasöründen çalışır; paketteki Build\Final\ dosyaları oraya konur
set "EPIC_KUR="
if not exist "%KOK%\Build\Final\BioshockHD.exe" if exist "%KOK%\Build\FinalEpic\BioshockHD.exe" set "EPIC_KUR=1"
rem paketleri bul; her paketin dosyalarını TRL_ ile başlayan değişkenlerle işaretle (sahipsiz dosya araması için)
set "PAKETLER="
set "LISTE_BOZUK="
for %%N in (TR_Altyazi TR_Dublaj TR_Mod) do if exist "%KOK%\%%N\liste.txt" call :bul %%N
for %%N in (TR_Altyazi TR_Dublaj TR_Mod) do if not exist "%KOK%\%%N\liste.txt" call :listesiz %%N
if defined LISTE_BOZUK goto :son_hata
if not defined PAKETLER goto :paket_yok
set "HATA=0"
set "YEDEKSIZ=0"
set "UYARI=0"
rem her paketin sürüm bilgisi: S_ sürüm, O_ oyun sürümü, K_ ortak ekran kuşağı
for %%N in (%PAKETLER%) do call :oku_bilgi %%N
rem bağımlılık: bir paketin gerektirdiği paket (mod için dublaj) oyunun klasöründe ve yeterince yeni olmalı
for %%N in (%PAKETLER%) do call :gerek_denetle %%N
if "%HATA%"=="1" goto :son_hata
rem dil dosyaları: paketin dil yuvası oyunun KENDİ dil dosyalarına da dayanır (ör. Korece için 20 harita dosyası);
rem bazı kopyalarda öbür diller silinmiştir, o zaman oyun İngilizce açılır. Eksikse hiçbir şeye dokunmadan durur.
for %%N in (%PAKETLER%) do call :dil_dosya_denetle %%N
if "%HATA%"=="1" goto :son_hata
rem sürüm uyarıları: farklı oyun sürümleri için yapılmış paketler, eski ortak ekranlar
set "ILK_P="
set "KMAX="
set "PMAX="
set "KESKI=0"
rem oyunun kendi sürümü (oyunda "Game version" diye görünen): Build\Final\Version.ini ChangeNumber (Epic'te Build\FinalEpic\Version.ini)
set "OYUN_SURUM="
set "VER_INI=%KOK%\Build\Final\Version.ini"
if defined EPIC_KUR set "VER_INI=%KOK%\Build\FinalEpic\Version.ini"
if exist "%VER_INI%" for /f "usebackq tokens=2 delims==" %%V in (`type "%VER_INI%" 2^>nul ^| findstr /b /c:"ChangeNumber="`) do set "OYUN_SURUM=v1.0.%%V"
for %%N in (%PAKETLER%) do call :surum_karsilastir %%N
for %%N in (%PAKETLER%) do call :kusak_uyar %%N
rem 1. tur: yalnız denetim, hiçbir dosya değişmez
set "ZORLA="
set "PAKET_EKSIK="
for %%N in (%PAKETLER%) do call :denetle_paket %%N
if defined PAKET_EKSIK goto :paket_eksik
if "%HATA%"=="1" goto :uymuyor
:devam
rem "kurulu" kayıtları: paket daha önce bu listeyle kurulduysa yerindeki dosyaları atlanır. _kurulu\_tamam son çalıştırmanın hatasız bittiğini söyler:
rem iş başlarken silinir, bütün kayıtlar yazılınca en son konur. O yoksa hiçbir dosya atlanmaz: yarıda kesilen ya da hata veren kurulumdan sonra yarım
rem dosya da, öbür paketin bıraktığı ortak dosya da "yerinde" sanılmaz.
for %%N in (TR_Altyazi TR_Dublaj TR_Mod) do set "KURULU_%%N="
for %%N in (%PAKETLER%) do if exist "%YEDEK%\_kurulu\%%N.txt" fc /b "%YEDEK%\_kurulu\%%N.txt" "%KOK%\%%N\liste.txt" >nul 2>nul && set "KURULU_%%N=1"
set "DEGISTI="
if not exist "%YEDEK%\_kurulu\_tamam" set "DEGISTI=1"
rem daha önce kurulmuş bir paket değişmiş ya da klasörü silinmişse de atlanmaz: iki paketin ortak dosyası onun eski hâli kalmış olabilir, boyu aynı
rem olduğu için boyundan anlaşılmaz (TR_Mod'un dosyaları yalnız onundur, o sayılmaz; yeni eklenen paketin kaydı yoktur, o da sayılmaz)
for %%N in (TR_Altyazi TR_Dublaj TR_Mod) do if /i not "%%N"=="TR_Mod" if exist "%YEDEK%\_kurulu\%%N.txt" if not defined KURULU_%%N set "DEGISTI=1"
if defined DEGISTI for %%N in (TR_Altyazi TR_Dublaj TR_Mod) do set "KURULU_%%N="
if exist "%YEDEK%\_kurulu\_tamam" del /f /q "%YEDEK%\_kurulu\_tamam" >nul 2>nul
if exist "%YEDEK%\_kurulu\_tamam" goto :kayit_kilitli
echo Dosyalar kopyalanıyor, birkaç dakika sürebilir. Bitene kadar pencereyi kapatma.
rem önceki bir çalıştırma yedek alırken kapatıldıysa yarım kopyası paket klasöründe kalmıştır
for %%N in (TR_Altyazi TR_Dublaj TR_Mod) do if exist "%KOK%\%%N\_yedek_dosyasi.tmp" del /f /q "%KOK%\%%N\_yedek_dosyasi.tmp"
rem 2. tur: klasörü silinmiş paketlerin dosyaları asılına döner
if exist "%YEDEK%\" call :sahipsiz_geri_al
if "%HATA%"=="1" goto :yarim
rem 3. tur: asılları yedekle, paketlerin dosyalarını koy
for %%N in (%PAKETLER%) do call :kur_paket %%N
rem ortak ekranlarda en yeni kuşak kazanır: eski paket sonra kurulduysa en yeninin dosyaları yeniden konur
set "KESKI_ZORLA="
if "%KESKI%"=="1" set "KESKI_ZORLA=1"
if "%KESKI%"=="1" call :kur_paket %PMAX%
set "KESKI_ZORLA="
if "%HATA%"=="1" goto :yarim
rem kayıtlar: önce hepsi silinir (klasörü silinmiş paketinki de, salt okunur olan da), sonra kurulan paketlerin listesi yazılır; silinemeyen ya da
rem yazılamayan yoksa en son _tamam konur
if not exist "%YEDEK%\_kurulu\" mkdir "%YEDEK%\_kurulu" >nul 2>nul
for %%N in (TR_Altyazi TR_Dublaj TR_Mod) do if exist "%YEDEK%\_kurulu\%%N.txt" del /f /q "%YEDEK%\_kurulu\%%N.txt" >nul 2>nul
set "KAYIT_HATA="
for %%N in (TR_Altyazi TR_Dublaj TR_Mod) do if exist "%YEDEK%\_kurulu\%%N.txt" set "KAYIT_HATA=1"
for %%N in (%PAKETLER%) do copy /y /b "%KOK%\%%N\liste.txt" "%YEDEK%\_kurulu\%%N.txt" >nul 2>nul || set "KAYIT_HATA=1"
if not defined KAYIT_HATA type nul 2>nul > "%YEDEK%\_kurulu\_tamam"
echo.
echo KURULDU:
for %%N in (%PAKETLER%) do call :bilgi %%N
echo.
call :dil_denetle
if defined ZORLA echo DİKKAT: sürüm uyumsuzken YİNE DE kuruldu. Oyunda bozulma görürsen Kaldir.bat ile eski hâline döndür.
if "%UYARI%"=="1" echo YUKARIDAKİ UYARILARA BAK: eski paketin yenisini depodan indir: github.com/akintolgaa/bioshock-1-tr
if "%YEDEKSIZ%"=="1" echo NOT: bazı dosyalar zaten TR hâliyle duruyordu, daha önce elle kopyalanmış; asılları yedeklenemedi. Kaldırırken Steam'de dosya bütünlüğünü doğrula.
echo Asıl dosyaların yedeği "TR_yedek" klasöründe; silme. Hepsini kaldırmak için Kaldir.bat.
goto :son

:bul
set "PAKETLER=%PAKETLER% %1"
set "SATIR_SAY=0"
set "SATIR_ADET="
set "LISTE_SON="
for /f "usebackq tokens=1,2 delims= " %%X in ("%KOK%\%1\liste.txt") do if "%%X"=="#adet" set "SATIR_ADET=%%Y"
for /f "usebackq tokens=1 delims= " %%X in ("%KOK%\%1\liste.txt") do if "%%X"=="#son" set "LISTE_SON=1"
for /f "usebackq eol=# tokens=1 delims=|" %%A in ("%KOK%\%1\liste.txt") do call :bul_isaret "%%A"
rem liste okunamadıysa (kilitli, boş) ya da yarımsa paketin dosyaları "sahipsiz" sanılıp geri alınırdı: hiçbir şeye dokunmadan durulur
if "%SATIR_SAY%"=="0" goto :bul_bozuk
rem eski paketlerin listesinde #adet ve #son yok: onlarda yalnız boş olmadığına bakılır
if not defined SATIR_ADET exit /b 0
if defined LISTE_SON if "%SATIR_SAY%"=="%SATIR_ADET%" exit /b 0
:bul_bozuk
set "LISTE_BOZUK=1"
echo KURULMADI: %1 klasöründeki liste.txt yok, okunamadı ya da yarım. Hiçbir şey değişmedi.
echo Zip dosyasını oyunun klasörüne yeniden çıkar, sonra Kur.bat'ı yeniden çalıştır.
echo Kaldırmak istiyorsan: hepsi için Kaldir.bat; yalnız %1 için klasörünün tamamını sil, kalan paketin Kur.bat'ını çalıştır.
exit /b 0
:listesiz
rem klasöründe paketten bir şey duruyor ama listesi yok: zip yarım çıkmış ya da liste silinmiş; paket "kaldırılmış" sayılmaz (boş klasör sayılır)
if exist "%KOK%\%1\dosyalar\" goto :bul_bozuk
if exist "%KOK%\%1\Kur.bat" goto :bul_bozuk
if exist "%KOK%\%1\Kaldir.bat" goto :bul_bozuk
exit /b 0
:bul_isaret
set /a SATIR_SAY+=1
call :hedef_yol "%~1"
set "TRL_%HY%=1"
exit /b 0
:hedef_yol
rem paketteki yol - oyundaki yol (HY): Epic kurulumunda Build\Final\ ile başlayan yol Build\FinalEpic\ olur, ötekiler aynı kalır
set "HY=%~1"
if defined EPIC_KUR if /i "%HY:~0,12%"=="Build\Final\" set "HY=Build\FinalEpic\%HY:~12%"
exit /b 0

:dil_dosya_denetle
set "EKSIK=0"
set "ORNEK="
for /f "usebackq tokens=1,* delims= " %%X in ("%KOK%\%1\liste.txt") do if "%%X"=="#gerekli" if not exist "%KOK%\%%Y" call :eksik_say "%%Y"
if "%EKSIK%"=="0" exit /b 0
echo KURULMADI: %1 için oyunun kendi dil dosyalarından %EKSIK% tanesi bu kopyada yok, örneğin: %ORNEK%
echo Bu kopyada o dil silinmiş. Paket kurulsa da oyun İngilizce açılır; dil dosyaları tam bir kurulum gerekir (ör. Steam).
echo %1 klasörünü silersen öbür TR paketleri kurulabilir.
set "HATA=1"
exit /b 0
:eksik_say
set /a EKSIK+=1
if not defined ORNEK set "ORNEK=%~1"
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
echo KURULMADI: %1 için %2 en az %3 sürümü olmalı, oyunun klasöründeki %GS%. %2 eski: yenisini depodan indir: github.com/akintolgaa/bioshock-1-tr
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
rem Epic yapısının numarası Steam'inkinden başka: numara uyarısı verilmez, dosyalar aşağıda tek tek denetlenir
if defined EPIC_KUR goto :sk_paketler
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
call :hedef_yol "%~1"
set "H=%KOK%\%HY%"
set "Y=%YEDEK%\%HY%"
call :boy "%KOK%\%P%\dosyalar\%~1"
rem modun ayar dosyasını oyuncu paketin içinde de değiştirmiş olabilir: onda boyuna değil, son satırına (paket=) bakılır; okunamıyorsa dosya yarım ya da kilitli
if /i not "%~nx1"=="TurkceDublaj_GeriBildirim.ini" goto :d_paket_boy
type "%KOK%\%P%\dosyalar\%~1" 2>nul | findstr /b /i /c:"paket=" >nul && goto :d_paket_tam
goto :d_paket_eksik
:d_paket_boy
if not "%BOY%"=="%~3" goto :d_paket_eksik
:d_paket_tam
rem yedeği ya da "biz ekledik" işareti olan dosyayı daha önce biz koyduk: oyundaki hâli silinmiş ya da yarım kalmış olsa da yeniden konur
if exist "%Y%" exit /b 0
if exist "%Y%.TR_eklendi" exit /b 0
call :boy "%H%"
if "%~4"=="ekle" goto :d_ekle
if not exist "%H%" goto :d_yok
call :beklenen "%~1" "%~2" "%~3"
if "%BOY%"=="%BEKLENEN%" exit /b 0
if "%BOY%"=="%~3" goto :d_yedeksiz
rem Epic'te iki boy denendi (:beklenen): ikisi de yazılır, yoksa Epic oyuncusunun bildirdiği satır Steam boyunu tek ölçü sanıyordu
if defined EPIC_KUR for /f "usebackq tokens=2 delims=|" %%E in (`type "%KOK%\%P%\liste.txt" 2^>nul ^| findstr /b /l /i /c:"#epic %~nx1|"`) do set "BEKLENEN=%~2 (Epic'te %%E)"
echo UYMUYOR [%P%]: %~1 - oyundaki boy %BOY%, beklenen %BEKLENEN%
set "HATA=1"
exit /b 0
:d_ekle
if not exist "%H%" exit /b 0
rem modun ayar dosyası adından bizimdir; oyuncu değiştirmiş, yedek klasörü silinmiş olabilir
if /i "%~nx1"=="TurkceDublaj_GeriBildirim.ini" exit /b 0
rem modun veri klasöründeki dosyamız (satirlar.tsv) klasörünün adından bizimdir: elle kurulmuş başka sürümünkinin boyu başka olur (12-27)
for %%Z in ("%~dp1.") do if /i "%%~nxZ"=="TurkceDublaj_GeriBildirim" exit /b 0
rem boyu bizimkiyle aynı: bizim dosyamız (elle kopyalanmış ya da yedek klasörü silinmiş), kurarken işareti konur
if "%BOY%"=="%~3" exit /b 0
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
echo PAKETTE EKSİK YA DA YARIM [%P%]: %~1
set "PAKET_EKSIK=%P%"
exit /b 0

:beklenen
rem oyundaki asıl dosyanın boyu: listedeki (%2). Epic'te haritaların aslı Steam'inkinden başka boyda: oyundaki dosya listenin "#epic ad|boy"
rem satırındaki boydaysa asıl odur (BOY önce ölçülmüş olmalı). Liste type ile okutulur: findstr Windows'un diline uymayan harfli klasörde açamıyor.
set "BEKLENEN=%~2"
if not defined EPIC_KUR exit /b 0
if "%BOY%"=="%~2" exit /b 0
if "%BOY%"=="%~3" exit /b 0
type "%KOK%\%P%\liste.txt" 2>nul | findstr /x /l /i /c:"#epic %~nx1|%BOY%" >nul && set "BEKLENEN=%BOY%"
exit /b 0

:sahipsiz_geri_al
rem yedekteki her dosya: bulunan paketlerin hiçbiri onu yazmıyorsa (paketin klasörü silinmiş) asılını geri koy
type nul 2>nul > "%GECICI%" || goto :sg_hata
dir /s /b /a-d "%YEDEK%" > "%GECICI%" 2>nul
rem liste tam mı (disk dolmuş olabilir): satır sayısı yedekteki dosya sayısıyla aynı olmalı, yoksa silinen paketin dosyaları oyunda kalırdı
set "LISTE_SAY="
set "YEDEK_SAY="
for /f "usebackq" %%C in (`type "%GECICI%" ^| "%SystemRoot%\System32\find.exe" /c /v ""`) do set "LISTE_SAY=%%C"
for /f "usebackq" %%C in (`dir /s /b /a-d "%YEDEK%" 2^>nul ^| "%SystemRoot%\System32\find.exe" /c /v ""`) do set "YEDEK_SAY=%%C"
if not defined LISTE_SAY goto :sg_hata
if not "%LISTE_SAY%"=="%YEDEK_SAY%" goto :sg_hata
for /f "usebackq delims=" %%F in ("%GECICI%") do call :sahipsiz "%%F"
del /f /q "%GECICI%" >nul 2>nul
exit /b 0
:sg_hata
del /f /q "%GECICI%" >nul 2>nul
echo   YAPILAMADI: %BEN%\_yedek_listesi.tmp yazılamadı (yazma izni yok ya da disk dolu). Kur.bat'ı yönetici olarak çalıştır.
set "HATA=1"
exit /b 0

:sahipsiz
set "TAM=%~1"
call set "R=%%TAM:%YEDEK%\=%%"
rem listenin son satırı kesilmişse (dolu disk) yedek klasörünün yolu bile bitmemiş ya da bir klasörü gösteriyor olabilir: klasörde copy hata vermez,
rem aşağıdaki del ise içindeki bütün yedekleri silerdi. Soru "\*" ile: ağ sürücüsünde "dosya\" sıradan dosya için de "var" döner
if /i "%R%"=="%TAM%" goto :s_hata
if exist "%TAM%\*" goto :s_hata
if /i "%R:~0,8%"=="_kurulu\" exit /b 0
if /i "%R:~0,5%"=="_dil\" exit /b 0
if /i "%R:~0,15%"=="_dil_kullanici\" exit /b 0
set "EK="
if /i "%R:~-11%"==".TR_eklendi" set "EK=1"
if defined EK set "R=%R:~0,-11%"
rem modun ayar dosyası oyunun aslı olamaz: eski "yine de kur" onu asıl diye yedeklemişse de geri konmaz, silinir
if /i "%~nx1"=="TurkceDublaj_GeriBildirim.ini" set "EK=1"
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
echo   YAPILAMADI: "%R%"
set "HATA=1"
exit /b 0

:kur_paket
rem paket daha önce bu listeyle kurulduysa (:devam'da bakıldı) yerindeki dosyaları atlanır, yalnız eksik/değişmiş olan konur
set "P=%1"
set "ADET=0"
set "ATLANAN=0"
set "KURULU="
if defined KURULU_%P% set "KURULU=1"
for /f "usebackq eol=# tokens=1-4 delims=|" %%A in ("%KOK%\%P%\liste.txt") do call :kur "%%A" "%%B" "%%C" "%%D"
if "%ADET%"=="0" echo   %P%: zaten kuruluydu, dokunulmadı
if not "%ADET%"=="0" echo   %P%: %ADET% dosya kondu, %ATLANAN% dosya zaten yerindeydi
exit /b 0

:kur
rem yedek kuralı: asıl dosya bir kez yedeklenir; "yine de kur" (ZORLA) kipinde oyunun o anki dosyası da asıl sayılır
call :hedef_yol "%~1"
set "H=%KOK%\%HY%"
set "Y=%YEDEK%\%HY%"
for %%Z in ("%Y%") do if not exist "%%~dpZ" mkdir "%%~dpZ"
call :boy "%H%"
if /i "%~nx1"=="TurkceDublaj_GeriBildirim.ini" goto :k_ayar
call :beklenen "%~1" "%~2" "%~3"
rem boyu aslıyla aynı olan dosyanın yerinde olup olmadığı boyundan anlaşılmaz: o hep yeniden konur
if defined KURULU if not defined KESKI_ZORLA if not "%~2"=="%~3" if "%BOY%"=="%~3" goto :k_atla
if exist "%Y%" if "%BOY%"=="%BEKLENEN%" if not "%BEKLENEN%"=="%~3" goto :k_yedek_tazele
if exist "%Y%" goto :k_koy
rem "biz ekledik" işareti var ama oyunda asıl boyda dosya duruyor: zorla kurulumda eksik olan aslı Steam doğrulaması geri getirmiş → yedeklenir
if exist "%Y%.TR_eklendi" if not "%BEKLENEN%"=="%~3" if "%BOY%"=="%BEKLENEN%" goto :k_asil_geldi
if exist "%Y%.TR_eklendi" goto :k_koy
if "%~4"=="ekle" goto :k_ekle
if "%BOY%"=="%BEKLENEN%" goto :k_yedekle
rem zorla değilken bilinmeyen boy: 1. tur bu dosyayı tanımıştı, bu turda tanınmadı (liste o an okunamadı) → yedeksiz üstüne yazılmaz
if not defined ZORLA if exist "%H%" if not "%BOY%"=="%~3" goto :k_yedekle
if not defined ZORLA goto :k_koy
if not exist "%H%" goto :k_isaretle
if "%BOY%"=="%~3" goto :k_yedeksiz
goto :k_yedekle
:k_ekle
if not exist "%H%" goto :k_isaretle
rem boyu bizimkiyle aynı, işareti yok: bizim dosyamız; işaretlenmezse Kaldir.bat onu oyunda bırakırdı
if "%BOY%"=="%~3" goto :k_isaretle
for %%Z in ("%~dp1.") do if /i "%%~nxZ"=="TurkceDublaj_GeriBildirim" goto :k_isaretle
if not defined ZORLA goto :k_koy
rem zorla: oyunda bizim olmayan bir dosya var (ör. başka bir modun DLL'i) → asıl gibi yedeklenir, Kaldir.bat geri koyar
:k_asil_geldi
del /f /q "%Y%.TR_eklendi" >nul 2>nul
rem işaret duruyorsa (başka program tutuyor) yedek alınmaz: ikisi yan yana kalırsa Kaldir.bat geri koyduğu aslı siler
if exist "%Y%.TR_eklendi" goto :k_yedek_bozuk
:k_yedekle
rem önce geçici ada: Windows kopyası dosyayı baştan tam boyuna getirir; pencere o sırada kapatılırsa boyu tam, içi yarım bir dosya kalır ve
rem sonraki çalıştırma onu oyunun aslı sanırdı. Kopya bitince adı değişir (move tek adımdır).
for %%Z in ("%Y%") do if not exist "%%~dpZ" goto :k_yedek_bozuk
copy /y /b "%H%" "%YEDEK_GECICI%" >nul
if errorlevel 1 goto :k_yedek_bozuk
rem kopya tam mı: boyu oyundaki dosyanınkiyle aynı olmalı (disk dolmuş olabilir)
set "ASIL_BOY=%BOY%"
call :boy "%YEDEK_GECICI%"
if not "%BOY%"=="%ASIL_BOY%" goto :k_yedek_bozuk
set "DENEME=0"
:k_yedek_adla
move /y "%YEDEK_GECICI%" "%Y%" >nul 2>nul && if exist "%Y%" goto :k_koy
rem virüs tarayıcısı yeni dosyayı bir an tutabilir: birer saniye arayla yeniden denenir
set /a DENEME+=1
if %DENEME% GEQ 10 goto :k_yedek_bozuk
"%SystemRoot%\System32\ping.exe" -n 2 127.0.0.1 >nul
goto :k_yedek_adla
:k_yedek_bozuk
del /f /q "%YEDEK_GECICI%" >nul 2>nul
echo   YEDEKLENEMEDİ (disk dolu ya da yazma izni yok), dosyaya dokunulmadı:
goto :k_hata
:k_yedek_tazele
rem oyundaki dosya bu paketin beklediği asıl, ama yedekteki başka boyda (oyun güncellenmiş): oyundaki yeniden yedeklenir
set "SIMDI=%BOY%"
call :boy "%Y%"
set "YEDEK_BOY=%BOY%"
set "BOY=%SIMDI%"
if "%YEDEK_BOY%"=="%BEKLENEN%" goto :k_koy
goto :k_yedekle
:k_isaretle
rem oyunda olmayan dosya: "biz ekledik" işareti → Kaldir.bat siler
type nul > "%Y%.TR_eklendi"
if not exist "%Y%.TR_eklendi" goto :k_hata
goto :k_koy
:k_yedeksiz
set "YEDEKSIZ=1"
:k_koy
for %%Z in ("%H%") do if not exist "%%~dpZ" mkdir "%%~dpZ"
set "KONDU="
copy /y /b "%KOK%\%P%\dosyalar\%~1" "%H%" >nul && set "KONDU=1"
call :boy "%H%"
rem kopyanın kendisi de başarılı olmalı: üstüne yazılamayan dosyanın boyu yenisiyle aynı olabilir
if defined KONDU if "%BOY%"=="%~3" goto :k_kondu
rem ayar dosyası paketin içinde değiştirilmiş olabilir: kopyalandıysa yeter
if defined KONDU if /i "%~nx1"=="TurkceDublaj_GeriBildirim.ini" goto :k_kondu
rem yarım kalan ayar dosyası bırakılmaz: sonraki çalıştırmada oyuncunun dosyası sanılırdı (buraya yalnız dosya yokken ya da boşken gelinir)
if /i "%~nx1"=="TurkceDublaj_GeriBildirim.ini" del /q "%H%" >nul 2>nul
goto :k_hata
:k_kondu
set /a ADET+=1
exit /b 0
:k_atla
set /a ATLANAN+=1
exit /b 0
:k_ayar
rem MODUN AYAR DOSYASI oyuncunundur (işaret tuşu, Epic dili, veri klasörü; adresi silen ya da değiştiren gönderimi kapatmıştır):
rem dosya olduğu gibi kalır, yalnız paket= satırı bu paketinkiyle değişir. Yalnız dosya yoksa ya da tamamen boşsa (0 bayt) paketinki konur;
rem içinde ne yazarsa yazsın oyuncunundur: silinmiş gonder= geri getirilmez ("yarım kalmış mı" diye tahmin edilmez).
rem (findstr dosyayı kendisi açmaz, type ile okutulur: Windows'un diline uymayan harfli klasörde açamıyor)
if not exist "%Y%.TR_eklendi" type nul > "%Y%.TR_eklendi"
if not exist "%Y%.TR_eklendi" goto :k_hata
rem eski "yine de kur" bu dosyayı oyunun aslı diye yedeklemiş olabilir: bizim dosyamızın eski kopyası, Kaldir.bat onu geri koymasın
if exist "%Y%" del /f /q "%Y%"
if exist "%Y%" goto :k_hata
if not exist "%H%" goto :k_koy
if "%BOY%"=="0" goto :k_koy
type "%H%" >nul 2>nul || goto :k_hata
set "PAKET_S="
for /f "usebackq delims=" %%L in (`type "%KOK%\%P%\dosyalar\%~1" ^| findstr /b /i /c:"paket="`) do set "PAKET_S=%%L"
rem paketteki ayar dosyası okunamadı (kilitli) ya da findstr yok: oyuncunun dosyasına dokunulmaz
if not defined PAKET_S goto :k_hata
type "%H%" | findstr /x /i /c:"%PAKET_S%" >nul && goto :k_atla
rem yazılamayan klasörde aşağıdaki borunun yönlendirmesi bütün Kur.bat'ı iletisiz bitirirdi: önce denenir
type nul 2>nul > "%AYAR_GECICI%" || goto :k_hata
rem find: satır sonu olmayan son satırı tamamlar (yoksa paket= satırı ona yapışırdı)
type "%H%" | findstr /v /i /r /c:"^[ 	]*paket[ 	]*=" | "%SystemRoot%\System32\find.exe" /v "" > "%AYAR_GECICI%"
>> "%AYAR_GECICI%" echo %PAKET_S%
rem geçici dosya tam mı (öbür satırların sayısı aynı, paket= satırı var): değilse oyuncunun dosyasına dokunulmaz; move tek adımda değiştirir
set "SATIR_ONCE="
set "SATIR_SONRA="
for /f "usebackq" %%C in (`type "%H%" ^| findstr /v /i /r /c:"^[ 	]*paket[ 	]*=" ^| "%SystemRoot%\System32\find.exe" /c /v ""`) do set "SATIR_ONCE=%%C"
for /f "usebackq" %%C in (`type "%AYAR_GECICI%" ^| findstr /v /i /r /c:"^[ 	]*paket[ 	]*=" ^| "%SystemRoot%\System32\find.exe" /c /v ""`) do set "SATIR_SONRA=%%C"
if defined SATIR_ONCE if "%SATIR_ONCE%"=="%SATIR_SONRA%" type "%AYAR_GECICI%" | findstr /x /i /c:"%PAKET_S%" >nul && move /y "%AYAR_GECICI%" "%H%" >nul 2>nul
if exist "%AYAR_GECICI%" del /f /q "%AYAR_GECICI%" >nul 2>nul
type "%H%" | findstr /x /i /c:"%PAKET_S%" >nul || goto :k_hata
fc /b "%H%" "%KOK%\%P%\dosyalar\%~1" >nul 2>nul || echo   Modun ayar dosyasındaki değişikliklerin korundu.
set /a ADET+=1
exit /b 0
:k_hata
echo   YAPILAMADI [%P%]: %~1
set "HATA=1"
exit /b 0

:bilgi
for /f "usebackq tokens=1,* delims= " %%X in ("%KOK%\%1\liste.txt") do if "%%X"=="#bilgi" echo   %%Y
exit /b 0

:dil_denetle
rem OYUNUN DİLİ: oyuncuya söylenir, gerekirse değiştirmesi önerilir. Oyun dili hep Steam'e sorar
rem (ayar dosyasındaki Language satırı etkisiz, oyunda ölçüldü). Steam kurulumunda dil Steam'in kayıt dosyasından okunur ve
rem yalnız söylenir; Steam dışı kurulumda oyun klasöründeki ini dosyalarında değeri bir Steam dil adı olan Language satırı
rem aranır, gösterilir, sorulur; değişmeden önce dosyanın aslı TR_yedek\_dil altına alınır (Kaldir.bat geri koyar).
set "ISTENEN="
if exist "%KOK%\TR_Altyazi\liste.txt" set "ISTENEN=koreana"
if exist "%KOK%\TR_Altyazi\liste.txt" set "ISTENEN_AD=한국어 (Korece)"
if exist "%KOK%\TR_Dublaj\liste.txt" set "ISTENEN=italian"
if exist "%KOK%\TR_Dublaj\liste.txt" set "ISTENEN_AD=Italiano"
if not defined ISTENEN exit /b 0
set "STEAM_DIL="
set "ACF=%KOK%\..\..\appmanifest_409710.acf"
if exist "%ACF%" for /f "usebackq tokens=2" %%a in (`type "%ACF%" 2^>nul ^| findstr /i /c:"\"language\""`) do if not defined STEAM_DIL set "STEAM_DIL=%%~a"
if not defined STEAM_DIL goto :dil_ini
if /i "%STEAM_DIL%"=="%ISTENEN%" echo Oyunun Steam'deki dili: %STEAM_DIL% - Türkçe için doğru.
if /i "%STEAM_DIL%"=="%ISTENEN%" exit /b 0
echo Oyunun Steam'deki dili şu an: %STEAM_DIL%. Türkçe için Steam'de dili değiştir:
echo   Kütüphane ^> BioShock: Legacy Sürümü ^> sağ tık ^> Özellikler ^> Dil ^> %ISTENEN_AD%
exit /b 0
:dil_ini
if exist "%KOK%\.egstore\" goto :dil_epic
set "DIL_DOSYA="
set "DIL_DEGER="
for /r "%KOK%" %%F in (*.ini) do call :dil_ara "%%F"
if defined DIL_DOSYA goto :dil_bulundu
echo Oyunun dil ayarı bulunamadı. Türkçe için oyunun dilini %ISTENEN% (%ISTENEN_AD%) yap.
exit /b 0
:dil_epic
rem EPIC: oyun dilini Epic uygulamasının oyunu başlatırken verdiği dilden alır (uygulamanın kendi dili). Oyunun ayar
rem dosyasındaki Language satırı da, oyuna sonradan eklenen -epiclocale argümanı da etkisiz. Geri bildirim modu kuruluysa
rem o değeri kendisi Türkçe yuvaya çevirir; kurulu değilse Epic uygulamasının dili değiştirilir. Yalnız yol gösterilir.
if exist "%KOK%\TR_Mod\liste.txt" goto :dil_epic_mod
echo Epic kurulumu: oyun dilini Epic uygulamasının dilinden alır. Türkçe için Epic uygulamasında
echo   Ayarlar ^> Dil ^> %ISTENEN_AD% seç, sonra oyunu yeniden başlat. Bütün Epic uygulaması o dile geçer.
echo   Geri bildirim modlu paketi kurarsan buna gerek kalmaz: mod oyunu Türkçe açar.
exit /b 0
:dil_epic_mod
echo Epic kurulumu: geri bildirim modu kurulu; oyun, Epic uygulamasının dili değişmeden Türkçe açılır.
exit /b 0
:dil_bulundu
call set "DIL_GORELI=%%DIL_DOSYA:%KOK%\=%%"
if /i "%DIL_DEGER%"=="%ISTENEN%" echo Oyunun dil ayarı: %DIL_GORELI% - %DIL_DEGER%, Türkçe için doğru.
if /i "%DIL_DEGER%"=="%ISTENEN%" exit /b 0
echo Oyunun dil ayarı: "%DIL_GORELI%" dosyasında Language=%DIL_DEGER%. Türkçe için %ISTENEN% olmalı.
if defined TD_DIL goto :dil_degistir
if defined TD_SESSIZ exit /b 0
choice /c EH /n /m "Dil ayarını %ISTENEN% yapayım mı? [E/H] "
if errorlevel 2 exit /b 0
:dil_degistir
for %%Z in ("%YEDEK%\_dil\%DIL_GORELI%") do if not exist "%%~dpZ" mkdir "%%~dpZ"
if not exist "%YEDEK%\_dil\%DIL_GORELI%" copy /y /b "%DIL_DOSYA%" "%YEDEK%\_dil\%DIL_GORELI%" >nul
if not exist "%YEDEK%\_dil\%DIL_GORELI%" goto :dil_hata
powershell -NoProfile -ExecutionPolicy Bypass -Command "$e=[Text.Encoding]::GetEncoding(28591); $t=$e.GetString([IO.File]::ReadAllBytes($env:DIL_DOSYA)); $t=[regex]::Replace($t,'(?im)^([ \t]*language[ \t]*=[ \t]*)[A-Za-z]+',('${1}'+$env:ISTENEN)); [IO.File]::WriteAllBytes($env:DIL_DOSYA,$e.GetBytes($t))" 2>nul
rem gerçekten yazıldı mı: dosya yeniden okunur (salt okunur dosya, engellenmiş PowerShell)
set "DIL_HEDEF=%DIL_DOSYA%"
set "DIL_DOSYA="
call :dil_ara "%DIL_HEDEF%"
if /i not "%DIL_DEGER%"=="%ISTENEN%" goto :dil_yazilamadi
echo Dil ayarı %ISTENEN% yapıldı. Eski hâli yedekte; Kaldir.bat geri koyar.
exit /b 0
:dil_yazilamadi
rem dosya değişmediyse az önce alınan yedeği gereksiz: kalırsa Kaldir.bat salt okunur dosyada takılırdı
fc /b "%DIL_HEDEF%" "%YEDEK%\_dil\%DIL_GORELI%" >nul 2>nul && del /f /q "%YEDEK%\_dil\%DIL_GORELI%"
echo Dil ayarı değiştirilemedi: "%DIL_GORELI%" dosyasına yazılamadı (salt okunur olabilir). İçindeki Language satırını elle %ISTENEN% yap.
exit /b 0
:dil_hata
echo Dil ayarı değiştirilemedi: yedek alınamadı.
exit /b 0

:dil_ara
rem bir ini dosyası: TR klasörlerimiz atlanır; Language satırının değeri bir Steam dil adıysa ilk bulunan kaydedilir
if defined DIL_DOSYA exit /b 0
set "DY=%~1"
if not "%DY:\TR_=%"=="%DY%" exit /b 0
for /f "usebackq tokens=1,* delims==" %%a in (`type "%~1" 2^>nul ^| findstr /i /r /c:"^[ 	]*language[ 	]*="`) do call :dil_deger "%~1" "%%b"
exit /b 0
:dil_deger
if defined DIL_DOSYA exit /b 0
set "V=%~2"
set "V=%V: =%"
for %%L in (english italian koreana german french spanish latam schinese tchinese japanese russian polish brazilian portuguese turkish czech hungarian dutch swedish danish finnish norwegian thai ukrainian greek romanian bulgarian arabic vietnamese) do if /i "%%L"=="%V%" set "DIL_DOSYA=%~1"
if defined DIL_DOSYA set "DIL_DEGER=%V%"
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
rem en sık nedeni: "Tümünü ayıkla" zip'in adıyla bir klasör daha açar, TR_ klasörleri onun içinde kalır. Üstteki klasörlerde oyun
rem aranır; bulunursa nereye taşınacağı yazılır. Hiçbir şey kendiliğinden taşınmaz.
echo KURULMADI: "%BEN%" klasörü yanlış yerde. Hiçbir dosya değişmedi.
echo.
echo   Şu an burada:   "%KOK%\%BEN%"
set "UST="
for %%I in ("%KOK%\..") do set "ADAY=%%~fI"
call :oyun_mu
for %%I in ("%KOK%\..\..") do set "ADAY=%%~fI"
if not defined UST call :oyun_mu
if defined UST goto :yanlis_ust
echo   Olması gereken: oyunun ana klasörü, "Build" ve "ContentBaked" klasörlerinin yanı.
echo.
echo Zip'in içinden çalıştırdıysan önce zip'i çıkar. Zip'ten çıkan TR_ klasörlerinin hepsini oyunun ana klasörüne taşı,
echo sonra oradaki "%BEN%" klasöründen Kur.bat'ı çalıştır.
goto :son_hata
:oyun_mu
rem ContentBaked\pc yetmez: paketin kendi dosyalar klasöründe ve BioShock 2 de de var; oyunun exe dosyası da aranır
if not exist "%ADAY%\ContentBaked\pc\" exit /b 0
if exist "%ADAY%\Build\Final\BioshockHD.exe" set "UST=%ADAY%"
if exist "%ADAY%\Build\FinalEpic\BioshockHD.exe" set "UST=%ADAY%"
exit /b 0
:yanlis_ust
echo   Olması gereken: "%UST%\%BEN%"
echo.
echo Klasör oyunun ana klasöründe değil. Buradaki TR_ klasörlerinin hepsini "%UST%" içine taşı
echo (aynı adlı klasör varsa üstüne yaz), sonra oradaki "%BEN%" klasöründen Kur.bat'ı çalıştır.
goto :son_hata
:oyun_acik
echo Oyun açık. Oyunu kapatıp yeniden çalıştır.
goto :son_hata
:paket_yok
echo Kurulacak paket bulunamadı: TR_ klasörlerinin içinde liste.txt yok (zip eksik açılmış olabilir). Hiçbir şey değişmedi.
goto :son_hata
:kayit_kilitli
echo.
echo KURULMADI: TR_yedek\_kurulu klasöründeki kayıt silinemedi (başka bir program tutuyor ya da yazma izni yok). Hiçbir dosya değişmedi.
echo Biraz bekleyip yeniden çalıştır; olmazsa Kur.bat'ı yönetici olarak çalıştır.
goto :son_hata
:paket_eksik
echo.
echo KURULMADI: %PAKET_EKSIK% paketinin dosyalarından eksik ya da yarım olan var, hiçbir dosya değişmedi. Zip dosyasını oyunun klasörüne yeniden çıkar.
echo Aynı dosya yine kaybolursa virüs programın siliyor olabilir: karantinasına bak. Öbür TR paketlerini %PAKET_EKSIK% olmadan kurmak için onun klasörünü sil.
goto :son_hata
:uymuyor
echo.
echo Oyunun dosyaları bu paketlerin beklediği gibi değil; şimdiye kadar hiçbir dosya değişmedi. Olası nedenler:
echo  1. Oyun sürümün bu paketlerin yapıldığı sürüm değil (Steam dışı kurulum, repack, eski sürüm). Uyumlu paketler: github.com/akintolgaa/bioshock-1-tr
echo  2. Bir TR paketi daha önce elle kopyalanmış. Steam'de dosya bütünlüğünü doğrula, sonra Kur.bat'ı yeniden çalıştır.
echo.
echo YİNE DE KURABİLİRSİN: oyunun şu anki dosyaları "TR_yedek" klasörüne alınır, Kaldir.bat hepsini geri koyar.
echo Sürüm uymadığı için oyunda bozulma olabilir: menüler, yazılar, sesler ya da oyunun açılmaması. O zaman Kaldir.bat.
if defined TD_ZORLA goto :zorla
if defined TD_SESSIZ goto :son_hata
choice /c EH /n /m "Yine de kurulsun mu? [E/H] "
if errorlevel 2 goto :vazgecti
:zorla
set "ZORLA=1"
set "HATA=0"
echo.
goto :devam
:vazgecti
echo KURULMADI, hiçbir dosya değişmedi.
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
