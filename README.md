# BioShock: Legacy Sürümü — Türkçe altyazı ve Türkçe dublaj

Steam'deki **BioShock: Legacy Sürümü** (İngilizce Steam'de *BioShock: Legacy Edition*, oyunun klasörü `BioShock Remastered`)
için Türkçe yama ve dublaj. BioShock'un 2007'deki eski sürümünde ve BioShock 2'de çalışmaz.
**Steam sürümünde denedik.** Epic sürümü için destek 0.1.4 ile eklendi: [Epic sürümü](#epic-sürümü).

YouTube: **Tolga Akın** — https://www.youtube.com/@akintolgaa

## Hangi dosyayı indireyim?

[Son yayın: 0.1.10 (deneme)](https://github.com/akintolgaa/bioshock-1-tr/releases/tag/v0.1.10) sayfasındaki üç dosyadan
**yalnız birini** indir; her biri kendi içinde tamdır.

| Ne istiyorsun | Dosya | Steam'de seçilecek dil |
|---|---|---|
| Türkçe altyazı, İngilizce ses | `BioShock_1_Legacy_TR_Yalniz_Altyazi_0.1.10.zip` | 한국어 (Korece) |
| Türkçe dublaj ve Türkçe altyazı | `BioShock_1_Legacy_TR_Dublaj_ve_Altyazi_0.1.10.zip` | Italiano |
| Dublaj ve altyazı + geri bildirim modu | `BioShock_1_Legacy_TR_Dublaj_Altyazi_Mod_0.1.10.zip` | Italiano |

Batisfer konuşması, düşmanların ve bölüm içindeki kişilerin sözleri, açılış dahil 18 video da artık Türkçe. Yönetmen yorumu videoları İngilizce sesli, Türkçe altyazılı. Oyunun fragmanı İngilizce; Türkçesi olmayan sesler oyundaki asıl hâliyle çalar.

## Kurulum

1. **Oyunun klasörünü aç:** Steam > Kütüphane > BioShock: Legacy Sürümü > sağ tık > Yönet > Yerel dosyalara göz at.
   İçinde `Build` ve `ContentBaked` klasörleri olan klasör açılır.

   ![Steam: oyuna sağ tık, Yönet, Yerel dosyalara göz at](resimler/steam_yerel_dosyalar.png)

2. **Dosyaları kopyala:** oyun kapalıyken zip'i aç. `TR_Altyazi` ya da `TR_Dublaj` klasörünün içindeki `dosyalar` klasöründe
   duran `ContentBaked` klasörünü oyunun klasörüne kopyala. Windows sorunca "Hedefteki dosyaları değiştir"i seç.

3. **Dili seç:** Steam > BioShock: Legacy Sürümü > sağ tık > Özellikler > Dil: yukarıdaki tablodaki dil.

   ![Steam dil seçimi: Korece = Türkçe altyazı, Italiano = Türkçe dublaj ve Türkçe altyazı](resimler/steam_dil_secimi.png)

**Ya da kurulum yardımcısıyla:** zip'teki `TR_` klasörlerini olduğu gibi oyunun klasörüne koy, içlerinden birindeki `Kur.bat`'ı
çalıştır, sonra 3. adımdaki gibi dili seç.

```
BioShock Remastered\
   Build\
   ContentBaked\
   TR_Dublaj\       <- zip'ten (hangi dosyayı indirdiysen onun klasörleri)
   TR_yedek\        <- Kur.bat açar: oyunun asıl dosyaları, silme
```

`TR_` klasörleri `Build` ve `ContentBaked` ile **yan yana** durmalı. Windows'un "Tümünü ayıkla"sı zip'in adıyla fazladan bir klasör açar;
öyleyse `TR_` klasörlerini onun içinden çıkarıp oyunun klasörüne taşı.

`Kur.bat` oyun sürümünü denetler, asıl dosyaları `TR_yedek` klasörüne alır; `Kaldir.bat` hepsini geri koyar. İkisi de düz
yazıdır, çalıştırmadan önce Not Defteri ile açıp okuyabilirsin.

Dublajla altyazısız oynamak istersen oyunun ayarlarında **"Konuşma altyazıları"**nı kapat.

## Epic sürümü

0.1.4 ile eklendi. Bir katkıcı kendi Epic kurulumunda çalıştığını bildirdi; biz Epic'te deneyemedik. Denersen sonucu
[Issue #2](https://github.com/akintolgaa/bioshock-1-tr/issues/2)'ye yaz.

- **`Kur.bat` ile kur.** Epic'te oyun `Build\FinalEpic` klasöründen çalışır; yardımcı bunu tanır ve dosyaları doğru yere koyar.
- **Modlu dosyayı kurarsan** oyun, Epic uygulamasının dili değişmeden Türkçe açılır.
- **Modsuz kurarsan** Epic uygulamasının dilini değiştirmen gerekir: Ayarlar > Dil > Italiano (dublaj) ya da 한국어 (yalnız
  altyazı). Bütün Epic uygulaması o dile geçer.

Ayrıntı: [`gelistirici/EPIC.md`](gelistirici/EPIC.md).

## Geri bildirim modu (isteğe bağlı)

Modlu dosyada gelir. Oyun içinden sorunlu repliği ya da altyazıyı işaretleyip bize bildirmeni sağlar; oynamak için gerekmez.

- **Üç konum:** Esc menüsünde, listenin üstündeki anahtarla seçilir. Mod oyunun diline göre açılır: Italiano'da Dublaj,
  Korecede Altyazı.

  | Konum | Ne değerlendirilir |
  |---|---|
  | Dublaj | Türkçe ses ve altyazı |
  | Altyazı | Yalnız Türkçe altyazı (ses İngilizce çalarken) |
  | Kapalı | Mod kapanır: hiçbir şey göstermez, kaydetmez, göndermez |

  Yalnız altyazıyı değerlendirmek için: modlu dosyayı kur, `Yalniz_Altyazi` dosyasındaki `TR_Altyazi` klasörünü de oyunun
  klasörüne koyup `Kur.bat`'ı yeniden çalıştır, Steam'de 한국어 (Korece) seç.

- Oyun akarken **Tab**: o an çalan repliği "sorunlu" işaretler; replik, konuşmalı video ya da haritaya gömülü konuşma henüz Türkçe değilse "dublajı eksik" diye işaretler (3 saniye içinde yeniden basarsan geri alır). Söz içermeyen sesler (çığlık, öksürük, boğulma) işaretlenmez. Duraklatılan ya da araya kısa ses giren konuşmalar bitene dek takip edilir.

  ![Tab ile işaretlenen replik: altyazının üstünde "Sorunlu olarak işaretlendi" bildirimi](resimler/mod_tab_isaret.png)

- **Esc** menüsünde sağ üstte son 8 replik görünür: ▶ Türkçesini, EN İngilizcesini çalar (`[eksik]` Türkçe olmayanlar için); not yazıp "Gönder"e basabilirsin.
- **Esc** menüsünde dublaj elemanları görünür ama erişmek için tekrar **Tab** tuşuna basman gerekir. **Esc** ile tekrar oyun arayüzüne erişime dönersin.

  ![Esc menüsünde sağ üstte modun listesi: son dinlenen replikler, ▶ ve EN düğmeleri, işaret, Ayrıntılı panel ve Gönder](resimler/mod_esc_menusu.png)

- **Ayrıntılı panel:** Esc listesinin altındaki düğmeyle ya da bir repliğin yazısına basınca açılır.
  - "Duyduğun replikler" sekmesi: oyunda duyduğun replikler.
  - "Bütün replikler" sekmesi: oyunun bütün replikleri, aramalı. Dikkat: henüz duymadıklarını da gösterir, sürprizi bozabilir.
  - Her replikte Türkçe ve İngilizce metin, ▶ / EN ile dinleme, "Sorunlu" (Türkçe olmayanlarda "Dublajı eksik" ve "Altyazı") kartı, sorunun türü (dublaj mı metin mi),
    yanlış okunan kelimeye basıp işaretleme ve açıklama alanı.
  - "Hepsini gönder" beklemeden gönderir.
  - En altta, satırın başındaki "Kullanıcı:" kutusuna istersen bir ad yazabilirsin; bildirimin kimden geldiğini biliriz. Boş kalabilir.

  ![Ayrıntılı panel: solda duyulan replikler, sağda seçili repliğin Türkçe ve İngilizce metni, Sorunlu, Dublaj sorunlu / Metin sorunlu ve not alanı](resimler/mod_ayrintili_panel.png)

- Gönderilen: hangi replik, işaretin (`"dublajı eksik"` dahil), notun, işaretlediğin zaman ve rastgele bir oyuncu numarası; "Kullanıcı:" kutusuna
  bir ad yazdıysan o da. Hesap ya da bilgisayar bilgisi gönderilmez. Kaynak kodu: [`gelistirici/mod/`](gelistirici/mod/).

**Elle kurulum:** dublajı kurduktan sonra `TR_Mod\dosyalar` klasörünün içindeki `Build` klasörünü de oyunun klasörüne kopyala.
Oyunda başka bir modun `DINPUT8.dll`'i varsa üstüne yazma.

## Kaldırma

- Steam > BioShock: Legacy Sürümü > sağ tık > Özellikler > Yüklü Dosyalar > **"Oyun dosyalarının bütünlüğünü doğrula"**.
  Steam asıl dosyaları geri getirir. Sonra dili eski hâline al.
- Modu kurduysan `Build\Final\DINPUT8.dll` ve `Build\Final\TurkceDublaj_GeriBildirim.ini` dosyalarını da sil
  (Epic'te klasör `Build\FinalEpic`).
- `Kur.bat` ile kurduysan `Kaldir.bat` hepsini kaldırır.

## Uyumluluk

| Oyun sürümü (oyunda "Game version") | Steam yapı numarası | Uyumlu yayın |
|---|---|---|
| v1.0.29852 | 27327739 | 0.1.10 (deneme) |

## Güvenlik

- Program içeren tek dosya modun `DINPUT8.dll`'idir. Zip'ten başka bir **.exe ya da .dll** çıkıyorsa o dosya bizim değildir.
- Başka yerden "hazır kurulum" diye dağıtılan dosyalar bizim değildir; dosyaların bağlantıları yalnız bu sayfadadır.

## Geliştiriciler ve yapay zekâ asistanları için

Yamanın nasıl çalıştığı, Epic sürümüyle ilgili bilinenler, kurulum betikleri ve geri bildirim modunun kaynak kodu
[`gelistirici/`](gelistirici/) klasöründe. Yapay zekâ asistanları önce [`AGENTS.md`](AGENTS.md)'yi okur. Sorun bildirmek için
**Issue**, düzeltme göndermek için **Pull Request** aç. Depoya doğrudan `git push` yapılamaz: depoyu çatalla (Fork),
değişikliği kendi çatalına gönder, oradan Pull Request aç. Adım adım anlatım [`AGENTS.md`](AGENTS.md)'de.

## Lisans

Bu depodaki araçlar MIT lisanslıdır (`LICENSE`). Oyunun kendisi ve asıl dosyaları kendi sahiplerine aittir.
