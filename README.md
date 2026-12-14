# BioShock — Türkçe altyazı ve Türkçe dublaj

**Oyun:** BioShock Remastered. Steam'deki adı **BioShock: Legacy Sürümü** (İngilizce Steam'de *BioShock: Legacy Edition*).
"BioShock 2: Legacy" değil. Oyunun klasörünün adı hâlâ `BioShock Remastered`.

**Kanal:** YouTube'da **Tolga Akın** — https://www.youtube.com/@akintolga

Bu sayfada: Türkçe altyazı paketi, Türkçe dublaj paketinin bağlantısı, kurulum anlatımı ve oyun sürümüne göre uyumluluk
tablosu. Bütün paketlerin bağlantıları yalnız bu sayfadadır.

## Güvenlik

- **Kurulum elle, dosya kopyalayarak yapılır; hiçbir şey çalıştırmak zorunda değilsin.** Aşağıda adım adım anlatılıyor.
- Paketlerde oyunun veri dosyaları, üç bilgi dosyası (`OKU.txt`, `liste.txt`, `paket.json`) ve isteğe bağlı iki kurulum
  dosyası (`Kur.bat`, `Kaldir.bat`) bulunur. İkisi de düz yazıdır: çalıştırmadan önce Not Defteri ile açıp ne yaptığını
  okuyabilirsin.
- Zip'ten **.exe ya da başka bir program** çıkıyorsa o paket bizim değildir.
- **Başka yerden indirdiğin dosyaya tıklama.** "Ben paketledim, hazır kurulum" diye dağıtılan dosyalar bizim değildir.

## Paketler

| Paket | Nerede | İçinde | Steam'de seçilecek dil | Klasör |
|---|---|---|---|---|
| Türkçe altyazı | [altyazi-0.0.3](https://github.com/tolga636/bioshock-1-tr/releases/tag/altyazi-0.0.3) (deneme) | Yazılar Türkçe, sesler İngilizce | 한국어 (Korece) | `TR_Altyazi` |
| Türkçe dublaj | [dublaj-0.0.4](https://github.com/tolga636/bioshock-1-tr/releases/tag/dublaj-0.0.4) (deneme) | Türkçe sesler, bütün yazılar Türkçe | Italiano | `TR_Dublaj` |

**İkisi birlikte kurulabilir, birbirini bozmaz:** Korece seçince Türkçe altyazı ile İngilizce ses, Italiano seçince Türkçe
dublaj gelir. İngilizce dilin dosyalarına dokunulmaz. Dublaj paketinde henüz seslendirilmemiş replikler İngilizce çalar.

## Önce: oyun sürümün uyuyor mu?

Paketler oyunun belirli bir sürümü için yapılır. Oyunun sürümü oyunda **"Game version"** diye görünür (ör. `v1.0.29852`).
Son beş hane oyunun klasöründeki `Build\Final\Version.ini` dosyasının `ChangeNumber=` satırında da yazar. Kurulum yardımcısı
sürümü kendisi okur, uymuyorsa söyler.

| Oyun sürümü | Steam yapı numarası | Türkçe altyazı | Türkçe dublaj |
|---|---|---|---|
| v1.0.29852 | 27327739 | altyazi-0.0.3 (deneme) | dublaj-0.0.4 (deneme) |

Paketleri yalnız Steam sürümünde sınadık. Başka bir kurulumda denediysen sonucu bize yaz, tabloya işleyelim.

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

2. **Dosyaları kopyala:** oyun kapalıyken zip'i aç. Altyazı paketinde `TR_Altyazi\dosyalar` klasörünün **içindeki**
   `ContentBaked` klasörünü oyunun klasörüne kopyala (dublaj paketinde `TR_Dublaj\dosyalar`). Windows sorunca
   "Hedefteki dosyaları değiştir"i seç.

3. **Dili seç:** Steam > BioShock: Legacy Sürümü > sağ tık > Özellikler > Dil. Türkçe altyazı için **한국어 (Korece)**,
   Türkçe dublaj için **Italiano**.

   ![Steam dil seçimi: Korece = Türkçe altyazı, Italiano = Türkçe dublaj](resimler/steam_dil_secimi.png)

## İsteğe bağlı: kurulum yardımcısı

Zip'ten çıkan paket klasörünü (`TR_Altyazi` ya da `TR_Dublaj`) olduğu gibi oyunun klasörüne, `Build` ve `ContentBaked`ın
yanına koy. Oyun kapalıyken klasörün içindeki `Kur.bat`'ı çalıştır, sonra 3. adımdaki gibi dili seç.

```
BioShock Remastered\
   Build\
   ContentBaked\
   TR_Altyazi\      <- altyazı paketi (içinde Kur.bat, Kaldir.bat)
   TR_Dublaj\       <- dublaj paketi (varsa)
   TR_yedek\        <- Kur.bat açar: oyunun asıl dosyaları, silme
```

- `Kur.bat` **bütün paketlerde aynı dosyadır.** Hangisini çalıştırırsan çalıştır, oyunun klasöründe bulduğu bütün TR
  paketlerini kurar. Zaten kurulu olana dokunmaz.
- Önce bütün dosyaları denetler: oyun sürümün pakete uymuyorsa **hiçbir dosyayı değiştirmeden** durur ve nedenini söyler.
  Paketlerden biri eskiyse ya da başka bir oyun sürümü için yapılmışsa uyarır.
- Oyunun asıl dosyalarını `TR_yedek` klasörüne alır, sonra Türkçe dosyaları koyar.

## Kaldırma

- **Her zaman çalışan yol:** Steam > BioShock: Legacy Sürümü > sağ tık > Özellikler > Yüklü Dosyalar > "Oyun dosyalarının
  bütünlüğünü doğrula". Steam asıl dosyaları kendisi geri getirir. Sonra dili eski hâline al.
- `Kur.bat` ile kurduysan paket klasöründeki `Kaldir.bat` bütün TR paketlerini kaldırır.
- Yalnız bir paketi kaldırmak için o paketin klasörünü sil, kalan paketin `Kur.bat`'ını çalıştır.

## Geri bildirim modu (hazırlanıyor)

Oyun içinden sorunlu repliği tek tuşla işaretleyip bize bildirmeni sağlayacak isteğe bağlı bir mod. Dublaj paketiyle çalışır;
oynamak için gerekmez. Kaynak kodu ve derleme talimatı bu depoya eklenecek.

## Lisans

Bu depodaki araçlar MIT lisanslıdır (`LICENSE`). Oyunun kendisi ve asıl dosyaları kendi sahiplerine aittir.
