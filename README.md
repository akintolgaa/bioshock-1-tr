# BioShock: Legacy Sürümü — Türkçe altyazı ve Türkçe dublaj

**Oyun:** BioShock Remastered. Steam'deki adı **BioShock: Legacy Sürümü** (İngilizce Steam'de *BioShock: Legacy Edition*).
"BioShock 2: Legacy" değil. Oyunun klasörünün adı hâlâ `BioShock Remastered`. BioShock'un 2007'deki eski (Remastered
olmayan) sürümünde çalışmaz.

**Kanal:** YouTube'da **Tolga Akın** — https://www.youtube.com/@akintolga

Bu sayfada: Türkçe yama dosyaları, kurulum anlatımı ve oyun sürümüne göre uyumluluk tablosu. Bütün dosyaların bağlantıları
yalnız bu sayfadadır.

## Güvenlik

- **Kurulum istenirse elle, dosya kopyalayarak yapılabilir; hiçbir şey çalıştırmak zorunda değilsin.** Aşağıda adım adım
  anlatılıyor. İsteyen kurulum yardımcısını (`Kur.bat`) kullanır.
- Dosyalarda oyunun veri dosyaları, bilgi dosyaları (`OKU.txt`, `liste.txt`, `paket.json`) ve isteğe bağlı iki kurulum
  dosyası (`Kur.bat`, `Kaldir.bat`) bulunur. İkisi de düz yazıdır: çalıştırmadan önce Not Defteri ile açıp ne yaptığını
  okuyabilirsin.
- Program içeren tek dosya geri bildirim modlu olandır: içinde modun `DINPUT8.dll`'i var (aşağıda anlatılıyor). Zip'ten başka
  bir **.exe ya da .dll** çıkıyorsa o dosya bizim değildir.
- **Başka yerden indirdiğin dosyaya tıklama.** "Ben paketledim, hazır kurulum" diye dağıtılan dosyalar bizim değildir.

## Dosyalar — yalnız birini indir

[Son yayın: 0.1.0 (deneme)](https://github.com/tolga636/bioshock-1-tr/releases/tag/v0.1.0) sayfasında üç dosya var.
**Yalnız birini indir; her biri kendi içinde tamdır.**

| Dosya | İçinde | Steam'de seçilecek dil |
|---|---|---|
| `BioShock_1_Legacy_TR_Yalniz_Altyazi_0.1.0.zip` | Yazılar Türkçe, sesler İngilizce | 한국어 (Korece) |
| `BioShock_1_Legacy_TR_Dublaj_ve_Altyazi_0.1.0.zip` | Türkçe dublaj ve Türkçe altyazı (bütün yazılar Türkçe) | Italiano |
| `BioShock_1_Legacy_TR_Dublaj_Altyazi_Mod_0.1.0.zip` | Dublaj ve altyazı + geri bildirim modu | Italiano |

Dublajda henüz seslendirilmemiş replikler İngilizce çalar. İngilizce dilin dosyalarına dokunulmaz. Dublajla altyazısız oynamak
istersen oyunun ayarlarında **"Konuşma altyazıları"**nı kapat. Sonradan başka bir dosyayı
kurmak istersen öncekini kaldırmana gerek yok; birbirini bozmaz.

## Önce: oyun sürümün uyuyor mu?

Yama oyunun belirli bir sürümü için yapılır. Oyunun sürümü oyunda **"Game version"** diye görünür (ör. `v1.0.29852`). Son beş
hane oyunun klasöründeki `Build\Final\Version.ini` dosyasının `ChangeNumber=` satırında da yazar. Kurulum yardımcısı sürümü
kendisi okur, uymuyorsa söyler.

| Oyun sürümü | Steam yapı numarası | Uyumlu yayın |
|---|---|---|
| v1.0.29852 | 27327739 | 0.1.0 (deneme) |

Yalnız Steam sürümünde sınadık. Başka bir kurulumda denediysen sonucu bize yaz, tabloya işleyelim.

## Kurulum (elle, önerilen)

1. **Oyunun klasörünü aç:** Steam > Kütüphane > BioShock: Legacy Sürümü > sağ tık > Yönet > Yerel dosyalara göz at.
   Oyunun klasörü, içinde `Build` ve `ContentBaked` klasörleri yan yana duran klasördür (Steam'de örneğin
   `C:\Program Files (x86)\Steam\steamapps\common\BioShock Remastered`). Steam dışı kurulumda da bu iki klasörün durduğu yer.

   ```
   BioShock Remastered\      <- oyunun klasörü
      Build\
      ContentBaked\
   ```

   ![Steam: oyuna sağ tık, Yönet, Yerel dosyalara göz at](resimler/steam_yerel_dosyalar.png)

2. **Dosyaları kopyala:** oyun kapalıyken zip'i aç. İçindeki `TR_Altyazi` ya da `TR_Dublaj` klasörünü aç, onun içindeki
   `dosyalar` klasöründe duran `ContentBaked` klasörünü oyunun klasörüne kopyala. Windows sorunca "Hedefteki dosyaları
   değiştir"i seç. (Modlu dosyada ayrıca modun adımı var, aşağıda.)

3. **Dili seç:** Steam > BioShock: Legacy Sürümü > sağ tık > Özellikler > Dil. Yalnız altyazı için **한국어 (Korece)**,
   Türkçe dublaj ve Türkçe altyazı için **Italiano**.

   ![Steam dil seçimi: Korece = Türkçe altyazı, Italiano = Türkçe dublaj ve Türkçe altyazı](resimler/steam_dil_secimi.png)

## İsteğe bağlı: kurulum yardımcısı

Zip'ten çıkan klasörleri (`TR_Altyazi`, `TR_Dublaj`, `TR_Mod` — hangisi varsa) olduğu gibi oyunun klasörüne, `Build` ve
`ContentBaked`ın yanına koy. Oyun kapalıyken herhangi birinin içindeki `Kur.bat`'ı çalıştır, sonra 3. adımdaki gibi dili seç.

```
BioShock Remastered\
   Build\
   ContentBaked\
   TR_Altyazi\      <- "Yalniz_Altyazi" dosyasından
   TR_Dublaj\       <- "Dublaj_ve_Altyazi" ve "Dublaj_Altyazi_Mod" dosyalarından
   TR_Mod\          <- yalnız "Dublaj_Altyazi_Mod" dosyasından
   TR_yedek\        <- Kur.bat açar: oyunun asıl dosyaları, silme
```

Hangi dosyayı indirdiysen yalnız onun klasörleri olur. Her klasörün içinde aynı `Kur.bat` ve `Kaldir.bat` vardır.

- `Kur.bat` **her klasörde aynı dosyadır.** Hangisini çalıştırırsan çalıştır, oyunun klasöründe bulduğu bütün TR klasörlerini
  kurar. Zaten kurulu olana dokunmaz; modu dublaj olmadan kurmaz.
- Önce bütün dosyaları denetler. Oyun sürümün uymuyorsa nedenini söyler ve **sorar**: "yine de kur" dersen oyunun o anki
  dosyaları da yedeklenir, bozulma olursa `Kaldir.bat` hepsini geri koyar. Bir paket eskiyse ya da başka bir oyun sürümü için
  yapılmışsa uyarır.
- Seçilen dilin oyundaki kendi dosyalarına da bakar (ör. Korece haritalar). Bazı kopyalarda öbür diller silinmiş olur; o zaman
  oyun İngilizce açılacağı için kurmadan durur ve söyler.
- Oyunun asıl dosyalarını `TR_yedek` klasörüne alır, sonra Türkçe dosyaları koyar.
- Sonunda oyunun dilini söyler: Steam'de dil Steam'den okunur (değiştirmek gerekiyorsa nereden yapılacağını yazar). Steam dışı
  kurulumda oyun klasöründeki ayar dosyalarında `Language=` satırını bulur ve değiştirmeyi sorar; eski hâli yedeklenir.
- **Epic kurulumu:** oyun dili Epic uygulamasının dilinden alır. `Kur.bat` oyunun ayar dosyasındaki dili de değiştirmeyi
  sorar; oyun yine İngilizce açılırsa Epic uygulamasında Ayarlar > Dil > Italiano (dublaj) ya da 한국어 (altyazı) seç.

## Geri bildirim modu (isteğe bağlı, modlu dosyada)

Oyun içinden sorunlu repliği işaretleyip bize bildirmeni sağlar. Oynamak için gerekmez; yardım etmek isteyen kurar. Dublajla
çalışır.

- Oyun akarken **Tab**: o an çalan (ya da az önce biten) repliği "sorunlu" işaretler; 3 saniye içinde yeniden basarsan geri alır.
- **Esc** menüsü açıkken sağda son dinlediğin replikler görünür; Tab ile fareyi listeye alıp not yazabilir, "Gönder"e basabilirsin.
- Gönderilen: hangi replik, hangi sürüm, işaretin ya da "iyi", notun ve rastgele bir oyuncu numarası. Hesap ya da bilgisayar
  bilgisi okunmaz, gönderilmez.

**Elle kurulum:** dublajı kurduktan sonra (yukarıdaki 2. adım, `TR_Dublaj`), `TR_Mod\dosyalar` klasörünün içindeki `Build`
klasörünü de oyunun klasörüne kopyala. Oyunun `Build\Final` klasörüne üç şey eklenir:

```
BioShock Remastered\
   Build\
      Final\
         DINPUT8.dll                     <- mod
         TurkceDublaj_GeriBildirim.ini   <- modun ayarı
         TurkceDublaj_GeriBildirim\      <- modun verisi
```

Oyunda başka bir modun `DINPUT8.dll`'i varsa üstüne yazma; kurulum yardımcısı da ona dokunmaz.

`DINPUT8.dll` bir programdır: oyunun ses ve çizim çağrılarını izler, listeyi ekrana çizer, işaretlerini gönderir. Kaynak kodu ve
derleme talimatı bu depoya eklenecek.

## Kaldırma

- **Her zaman çalışan yol:** Steam > BioShock: Legacy Sürümü > sağ tık > Özellikler > Yüklü Dosyalar > "Oyun dosyalarının
  bütünlüğünü doğrula". Steam asıl dosyaları kendisi geri getirir. Sonra dili eski hâline al.
- **Modu kurduysan:** Steam doğrulaması eklenen dosyaları silmez. `Build\Final\DINPUT8.dll` ve
  `Build\Final\TurkceDublaj_GeriBildirim.ini` dosyalarını sil.
- `Kur.bat` ile kurduysan `Kaldir.bat` bütün TR paketlerini (mod dahil) kaldırır. Yalnız birini kaldırmak için o klasörü sil,
  kalanın `Kur.bat`'ını çalıştır.

## Lisans

Bu depodaki araçlar MIT lisanslıdır (`LICENSE`). Oyunun kendisi ve asıl dosyaları kendi sahiplerine aittir.
