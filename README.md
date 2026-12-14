# BioShock — Türkçe altyazı, Türkçe dublaj ve geri bildirim modu

Oyun: BioShock Remastered (Steam'deki yeni adıyla BioShock: Legacy Edition).
Kanal: YouTube'da **Tolga Akın** — https://www.youtube.com/@akintolga

Burada şunlar durur: Türkçe altyazı paketi, geri bildirim modu, kurulum anlatımı, isteğe bağlı kurulum yardımcısı ve
uyumluluk tablosu.
Türkçe dublaj (ses) paketi büyük olduğu için burada durmaz; bağlantısı kanaldaki rehber videosunun altındadır.

## ⚠ Güvenlik: önce bunu oku

- **Kurulum elle kopyalamayla yapılabilir; hiçbir şey çalıştırmak zorunda değilsin.** Aşağıda adım adım anlatılıyor.
- İsteyen için bir kurulum yardımcısı da var (`kurulum` klasörü). Kullanmak zorunlu değil. Düz yazıdır: çalıştırmadan önce
  Not Defteri ile açıp ne yaptığını okuyabilirsin.
- **Başka yerden indirdiğin dosyaya tıklama.** "Ben paketledim, hazır kurulum, indirip çalıştırın" diye dağıtılan dosyalar
  bizim değildir; içinde ne olduğunu bilemezsin.
- Resmî adres yalnız burasıdır: `github.com/tolga636/bioshock-1-tr`. Bu bağlantı kanaldaki videoların açıklamasında da
  yazar; ikisi birbirini göstermiyorsa yanlış yerdesin.
- Paket zip'lerinin içinde yalnız oyunun veri dosyaları ile üç bilgi dosyası bulunur: `OKU.txt` (anlatım), `liste.txt`
  (dosya listesi) ve `paket.json` (paketin künyesi). Üçü de düz yazıdır. Kurulum yardımcısı zip'in içinde gelmez, ayrı
  durur. Zip'in içinden .exe ya da .bat çıkıyorsa o paket bizim değildir.
- Oyun sürümünle **uyumlu paketi** indir (aşağıdaki tablo).

## Paketler

| Paket | Nerede | İçinde | Oyunda seçilecek dil |
|---|---|---|---|
| Türkçe altyazı | Bu deponun [Yayınlar](https://github.com/tolga636/bioshock-1-tr/releases) bölümünde | Yalnız yazılar Türkçe, sesler İngilizce | Korece (한국어) |
| Türkçe dublaj | Rehber videosunun altındaki bağlantı (hazırlanıyor) | Türkçe sesler + bütün yazılar Türkçe | Italiano |
| Geri bildirim modu (isteğe bağlı) | Bu depoda, kaynak koduyla (hazırlanıyor) | Sorunlu repliği oyun içinden bildirme | Dublajla aynı |

Altyazı paketiyle dublaj paketi **birlikte kurulmaz**: birini kurmadan önce öbürünü kaldır. Mod, dublaj paketinin üstüne kurulur.

### Oyunun klasörü hangisi?

İçinde **`Build`** ve **`ContentBaked`** klasörleri **yan yana** duran klasör. Adı kurulumdan kuruluma değişebilir, bu iki
klasör hep vardır. `ContentBaked`'ın ya da `Build`'in içine girme; bir üstündeki klasör oyunun klasörüdür.

```
BioShock Remastered\      <- oyunun klasörü (Steam'de bu ad; başka kurulumda farklı olabilir)
   Build   ContentBaked   ShaderCache```

- **Steam:** Kütüphane > BioShock: Legacy Sürümü > sağ tık > Yönet > Yerel dosyalara göz at. Steam doğrudan bu klasörü açar
  (örnek: `C:\Program Files (x86)\Steam\steamapps\common\BioShock Remastered`).
- **Başka kurulumlar** (Epic, kopya vb.): oyunu nereye kurduysan orada, yine `Build` ile `ContentBaked`'ın durduğu klasör.
  Paketleri yalnız Steam sürümünde sınadık; başka kurulumda dosyalar farklı olabilir.

## Kurulum (elle, önerilen — hiçbir şey çalıştırmadan)

1. Oyunun klasörünü aç: Steam > Kütüphane > **BioShock: Legacy** > sağ tık > Yönet > Yerel dosyalara göz at.
   (Kütüphanede adı "BioShock: Legacy Sürümü" ya da "BioShock: Legacy Edition"dır; "BioShock 2: Legacy" değil. İçinde `ContentBaked` ve `Build`
   klasörleri olan klasör açılır.)

   ![Steam: oyuna sağ tık, Yönet, Yerel dosyalara göz at](resimler/steam_yerel_dosyalar.png)

2. Oyun kapalıyken paketteki `TurkceDublaj\dosyalar` klasörünün **içindeki** `ContentBaked` klasörünü oyunun klasörüne kopyala.
   Windows sorunca "Hedefteki dosyaları değiştir"i seç.
3. Steam > BioShock: Legacy > sağ tık > Özellikler > Dil: kurduğun pakete göre dili seç.
   Türkçe dublaj kurduysan **Italiano (İtalyanca)**, Türkçe altyazı kurduysan **한국어 (Korece)**.

   ![Steam dil seçimi: İtalyanca = TR dublaj, Korece = TR altyazı](resimler/steam_dil_secimi.png)

**Kaldırma:** Steam > Özellikler > Yüklü dosyalar > "Oyun dosyalarının bütünlüğünü doğrula". Sonra dili eski haline al.

## İsteğe bağlı: kurulum yardımcısı (`kurulum/`)

İki dosya, paketle aynı yayında ayrı ayrı durur: `Kur.bat` ve `Kaldir.bat`. Bu depodaki `kurulum` klasöründekilerin
aynısıdır; indirmeden önce burada okuyabilirsin. Zip'in içinde gelmezler.

1. Zip'i aç; çıkan `TurkceDublaj` klasörünü oyunun klasörüne, yani `Build` ve `ContentBaked`'ın yanına koy.
2. `Kur.bat` ve `Kaldir.bat`'ı **o `TurkceDublaj` klasörünün içine**, `OKU.txt`'nin yanına kopyala:
   ```
   BioShock Remastered\
      Build\
      ContentBaked\
      TurkceDublaj\
         dosyalar\
         Kaldir.bat     <- buraya
         Kur.bat        <- buraya
         liste.txt
         OKU.txt
         paket.json
   ```
3. Oyun kapalıyken `Kur.bat`'ı çalıştır, sonra oyunun dilini değiştir.

- `Kur.bat` önce bütün dosyaları denetler; oyun sürümün pakete uymuyorsa **hiçbir dosyayı değiştirmeden** durur. Uyuyorsa asıl
  dosyaları `TurkceDublaj_yedek` klasörüne yedekler, sonra Türkçe dosyaları koyar.
- `Kaldir.bat` yedekteki asıl dosyaları geri koyar.
- İkisi de düz yazıdır: çalıştırmadan önce Not Defteri ile aç, oku.

## Oyun sürümü ve paket uyumluluğu

**Oyunun adı:** Steam, 10 Aralık 2026 güncellemesiyle oyunun adını "BioShock: Legacy Edition" yaptı; Türkçe Steam'de
adı "BioShock: Legacy Sürümü" diye görünür. Aynı oyun; klasörünün adı hâlâ `BioShock Remastered`.

**Oyun sürümünü nereden öğrenirim?** Steam'de Kütüphane'yi aç, oyuna sağ tıkla, **Özellikler**'e gir, **Güncellemeler**
sekmesine bak. Sayfanın altında yapı numarası (Build ID) yazar. Aşağıdaki tabloda o numaranın satırına bak.

Oyunun kendi numarası da var: oyunda "Game version: v1.0.29852" gibi görünür. Son beş hane, oyun klasöründeki
`Build\Final\Version.ini` dosyasındaki `ChangeNumber=` satırıyla aynıdır.

Numarayı bulamazsan da sorun olmaz: paketin içindeki `liste.txt` her dosyanın beklenen boyunu yazar; oyunundaki dosyalar
tutmuyorsa paket o sürüm için değildir. Kurulum yardımcısı bu denetimi kendisi yapar ve uymuyorsa hiçbir şeye dokunmadan durur.

**Steam dışı kurulumlar:** paketleri yalnız Steam sürümünde sınadık. Altyazı paketi oyunun Korece dil dosyalarını kullanır
(`ContentBaked\pc\Maps` içindeki `_kor.bsm` dosyaları); kurulumunda bunlar yoksa önce oyunun Korece dil dosyalarını ekle.
Denediysen sonucu bize yaz, tabloya işleyelim.

| Steam yapı numarası | Oyundaki sürüm (Game version) | Uyumlu ses paketi | Uyumlu altyazı paketi |
|---|---|---|---|
| 27327739 | v1.0.29852 (11 Aralık 2026 derlemesi) | henüz yayınlanmadı | altyazi-0.0.1 (deneme) |

## Geri bildirim modu (isteğe bağlı)

Oyun içinde sorunlu repliği tek tuşla işaretleyip bize bildirmeni sağlayan mod. **Dublajla oynamak için gerekmez.**
Kaynak kodu ve derleme talimatı bu depoya eklenecek (hazırlanıyor).

## Lisans

Bu depodaki araçlar MIT lisanslıdır (`LICENSE`). Oyunun kendisi ve asıl dosyaları kendi sahiplerine aittir.
