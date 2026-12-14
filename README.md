# BioShock — Türkçe altyazı, Türkçe dublaj ve geri bildirim modu

Oyun: BioShock Remastered (Steam'deki yeni adıyla BioShock: Legacy Edition).
Kanal: YouTube'da **Tolga Akın** — https://www.youtube.com/@akintolga

Bu depo **yalnız yardımcı araçları** barındırır. Dil paketlerinin kendisi (Türkçe ses paketi, Türkçe altyazı paketi) burada
**yoktur**; onları yalnız kanaldaki rehber videosunun altındaki bağlantıdan indir.

## ⚠ Güvenlik: önce bunu oku

- Resmî adres yalnız burasıdır: `github.com/tolga636/bioshock-1-tr`. Bu bağlantı kanaldaki videoların açıklamasında da
  yazar; ikisi birbirini göstermiyorsa yanlış yerdesin.
- **Bizim dil paketlerimizde hiçbir zaman çalıştırılan dosya olmaz** (.exe, .bat, .cmd, .ps1, .dll …). Paketin içinde yalnız
  oyunun kendi veri dosyaları vardır. İçinde böyle bir dosya olan paket **bizim değildir**.
- "Ben paketledim, hazır kurulum, direkt indirip çalıştırın" diye başka yerlerde dağıtılan dosyalara güvenme.
- Bu depodaki araçları **başka yerlerden indirme**. Yalnız buradan, paketinle ve oyun sürümünle **uyumlu sürümü** indir.
- Araçlar düz yazıdır ya da kaynak koduyla gelir: çalıştırmadan önce okuyabilir, istersen kendin derleyebilirsin.

## Paketler (yalnız rehber videosunun altında)

| Paket | İçinde | Oyunda seçilecek dil |
|---|---|---|
| Ses paketi (`TurkceDublaj_bs1_<sürüm>_steam.zip`) | Türkçe sesler + bütün yazılar Türkçe | Italiano |
| Altyazı paketi (`TurkceAltyazi_bs1_<sürüm>_steam.zip`) | Yalnız yazılar Türkçe, sesler İngilizce | Korece (한국어) |

İkisi **birlikte kurulmaz**: birini kurmadan önce öbürünü kaldır.

## Kurulum (elle, önerilen — hiçbir şey çalıştırmadan)

1. Oyunun klasörünü aç: Steam > Kütüphane > BioShock Remastered > sağ tık > Yönet > Yerel dosyalara göz at.
2. Oyun kapalıyken paketteki `TurkceDublaj\dosyalar` klasörünün **içindeki** `ContentBaked` klasörünü oyunun klasörüne kopyala.
   Windows sorunca "Hedefteki dosyaları değiştir"i seç.
3. Steam > BioShock Remastered > Özellikler > Dil: paketin `OKU.txt` dosyasında yazan dili seç.

**Kaldırma:** Steam > Özellikler > Yüklü dosyalar > "Oyun dosyalarının bütünlüğünü doğrula". Sonra dili eski haline al.

## İsteğe bağlı: kurulum yardımcısı (`kurulum/`)

`Kur.bat` / `Kaldir.bat`: paketin `TurkceDublaj` klasörünü oyunun klasörüne koyup bu iki dosyayı **o klasörün içine** kopyala.

- `Kur.bat` önce bütün dosyaları denetler; oyun sürümün pakete uymuyorsa **hiçbir dosyayı değiştirmeden** durur. Uyuyorsa asıl
  dosyaları `TurkceDublaj_yedek` klasörüne yedekler, sonra Türkçe dosyaları koyar.
- `Kaldir.bat` yedekteki asıl dosyaları geri koyar.
- İkisi de düz yazıdır: çalıştırmadan önce Not Defteri ile aç, oku.

## Oyun sürümü ve paket uyumluluğu

**Oyunun adı:** Steam, 10 Aralık 2026 güncellemesiyle oyunun adını "BioShock: Legacy Edition" yaptı. Aynı oyun; klasörünün adı hâlâ `BioShock Remastered`. Bu sayfada iki ad da aynı oyunu anlatır.

**Oyun sürümünü nereden öğrenirim?** Steam'de Kütüphane'yi aç, oyuna sağ tıkla, **Özellikler**'e gir, **Güncellemeler**
sekmesine bak. Sayfanın altında yapı numarası (Build ID) yazar. Aşağıdaki tabloda o numaranın satırına bak.

Oyunun kendi numarası da var: oyun klasöründe `Build\Final\Version.ini` dosyasını Not Defteri ile aç, `ChangeNumber=` satırına bak.

Numarayı bulamazsan da sorun olmaz: paketin içindeki `liste.txt` her dosyanın beklenen boyunu yazar; oyunundaki dosyalar
tutmuyorsa paket o sürüm için değildir. Kurulum yardımcısı bu denetimi kendisi yapar ve uymuyorsa hiçbir şeye dokunmadan durur.

**Steam dışı kurulumlar:** paketleri yalnız Steam sürümünde sınadık. Altyazı paketi oyunun Korece dil dosyalarını kullanır
(`ContentBaked\pc\Maps` içindeki `_kor.bsm` dosyaları); kurulumunda bunlar yoksa önce oyunun Korece dil dosyalarını ekle.
Denediysen sonucu bize yaz, tabloya işleyelim.

| Steam yapı numarası | Version.ini ChangeNumber | Uyumlu ses paketi | Uyumlu altyazı paketi |
|---|---|---|---|
| 27327739 | 29852 (11 Aralık 2026 derlemesi) | henüz yayınlanmadı | henüz yayınlanmadı |

## Geri bildirim modu (isteğe bağlı)

Oyun içinde sorunlu repliği tek tuşla işaretleyip bize bildirmeni sağlayan mod. **Dublajla oynamak için gerekmez.**
Kaynak kodu ve derleme talimatı bu depoya eklenecek (hazırlanıyor).

## Lisans

Bu depodaki araçlar MIT lisanslıdır (`LICENSE`). Oyunun kendisi ve asıl dosyaları kendi sahiplerine aittir; bu depo oyun
dosyası içermez.
