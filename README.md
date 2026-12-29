# BioShock Remastered (Legacy Sürümü) Türkçe yama: altyazı ve dublaj

Steam'deki **BioShock: Legacy Sürümü** (*BioShock: Legacy Edition*, *BioShock Remastered*) için Türkçe altyazı ve Türkçe dublaj.
2007'deki eski BioShock'ta ve BioShock 2'de çalışmaz.

- **Çeviri, dublaj ve mod yapay zekâ ile yapılmıştır.**
- **Deneme yayını.** Steam'de oyunun başını oynadık, seste ve altyazıda bir sorun görmedik; ilerideki bölümleri oyunda henüz açmadık.

YouTube: **Tolga Akın** — https://www.youtube.com/@akintolgaa

## İndir

[Son yayın: 0.1.12 (deneme)](https://github.com/akintolgaa/bioshock-1-tr/releases/tag/v0.1.12) sayfasındaki üç dosyadan
**yalnız birini** indir; her biri kendi içinde tamdır.

| Ne istiyorsun | Dosya | İndirme | Steam'de seçilecek dil |
|---|---|---|---|
| Türkçe altyazı, İngilizce ses | `BioShock_1_Legacy_TR_Yalniz_Altyazi_0.1.12.zip` | 104 MB | 한국어 (Korece) |
| Türkçe dublaj ve altyazı | `BioShock_1_Legacy_TR_Dublaj_ve_Altyazi_0.1.12.zip` | 1,91 GB | Italiano |
| Dublaj, altyazı ve geri bildirim modu | `BioShock_1_Legacy_TR_Dublaj_Altyazi_Mod_0.1.12.zip` | 1,91 GB | Italiano |

Zip açılınca altyazı 0,4 GB, dublaj 2,2 GB yer tutar; `Kur.bat` yedek için bir o kadar daha ister.

## Kurulum

1. **Oyunun klasörünü aç:** Steam > Kütüphane > BioShock: Legacy Sürümü > sağ tık > Yönet > Yerel dosyalara göz at.
   İçinde `Build` ve `ContentBaked` klasörleri olan klasör açılır.

   ![Steam: oyuna sağ tık, Yönet, Yerel dosyalara göz at](resimler/steam_yerel_dosyalar.png)

2. **Dosyaları kopyala:** oyun kapalıyken zip'i aç. `TR_Altyazi` ya da `TR_Dublaj` klasörünün içindeki `dosyalar` klasöründe
   duran `ContentBaked` klasörünü oyunun klasörüne kopyala. Windows sorunca "Hedefteki dosyaları değiştir"i seç.
   Modlu dosyada `TR_Mod\dosyalar` içindeki `Build` klasörünü de aynı yere kopyala. `Build\Final` klasöründe başka bir modun
   `DINPUT8.dll`'i varsa bunu yapma, üstüne yazarsın.

3. **Dili seç:** Steam > BioShock: Legacy Sürümü > sağ tık > Özellikler > Dil: yukarıdaki tablodaki dil.

   ![Steam dil seçimi: Korece = Türkçe altyazı, Italiano = Türkçe dublaj ve Türkçe altyazı](resimler/steam_dil_secimi.png)

**Ya da kurulum yardımcısıyla:** zip'ten çıkan `TR_` klasörlerini `Build` ve `ContentBaked` klasörlerinin yanına koy, içlerinden
birindeki `Kur.bat`'ı çalıştır, sonra dili seç. Oyun sürümünü denetler, asıl dosyaları `TR_yedek` klasörüne alır; `Kaldir.bat` geri
koyar. İkisi de düz yazıdır, çalıştırmadan önce Not Defteri ile okuyabilirsin.

**Güncelleme:** yeni zip'le ilk kurulumdaki yolu yinele (elle ya da `Kur.bat`), eskisini kaldırman gerekmez. `Kur.bat` modun ayar
dosyasında yaptığın değişikliği korur; elle kopyalarsan sıfırlanır. Elle kurmuşken `Kur.bat`'a geçeceksen önce Steam'de dosya
bütünlüğünü doğrula; modu da kurduysan `Build\Final\DINPUT8.dll` ile `Build\Final\TurkceDublaj_GeriBildirim\satirlar.tsv`
dosyalarını sil (klasörün kalanı işaretlerin ve notlarındır, dursun). Steam oyunu günceller ya da dosya bütünlüğünü doğrularsa
yama silinebilir; yeniden kur.

## Neler Türkçe

- Altyazılar ve menüler
- 2.606 ses: altyazılı 714 konuşmanın 687'si, düşmanların ve bölüm içindeki kişilerin sözleri, duyurular
- 18 video: açılış, plazmid tanıtımları, oyun sonları, Ekstralar menüsündeki iki tanıtım

Başlıca İngilizce kalanlar: oyunun fragmanı, yönetmen yorumu videolarının sesi (dublajlı dosyalarda Türkçe altyazılı), iki klasik
şarkı, yalnız isim söylenen birkaç söz. Birkaç uzun sahnede altyazı sesten biraz önce ya da sonra değişebilir.

## Sorun çıkarsa

| Belirti | Ne yap |
|---|---|
| Oyun İngilizce açılıyor | Steam'de dil değişmemiş: 3. adım. |
| Oyun İtalyanca ya da Korece açılıyor | Dosyalar yerine konmamış: 2. adımı yinele. |
| Altyazı yok (ya da istemiyorsun) | Oyunun ayarlarında "Konuşma altyazıları"nı aç ya da kapat. |
| `Kur.bat`: "yanlış yerde" | `TR_` klasörü `Build` ve `ContentBaked` ile yan yana durmalı. |
| `Kur.bat`: "UYMUYOR" | Steam'de dosya bütünlüğünü doğrula, `Kur.bat`'ı yeniden çalıştır. Epic'te [aşağıya bak](#epic-sürümü). |
| `Kur.bat`: "yazma izni yok" | Diskte yer varsa `Kur.bat`'a sağ tıkla, "Yönetici olarak çalıştır". |

Uyumlu oyun sürümü **v1.0.29852** (oyunda "Game version"). Çözülmezse [Issue aç](https://github.com/akintolgaa/bioshock-1-tr/issues):
oyun sürümünü, hangi dosyayı nasıl kurduğunu ve ne gördüğünü yaz.

## Kaldırma

`Kur.bat` ile kurduysan `Kaldir.bat`'ı çalıştır. Modla koyduğun işaretlerin durduğu `Build\Final\TurkceDublaj_GeriBildirim`
klasörünü bırakır; istemezsen elle sil. Elle kurduysan: Steam > BioShock: Legacy Sürümü > sağ tık > Özellikler > Yüklü
Dosyalar > "Oyun dosyalarının bütünlüğünü doğrula"; modu da kurduysan `Build\Final` klasöründeki `DINPUT8.dll` ve
`TurkceDublaj_GeriBildirim.ini` dosyalarını, `TurkceDublaj_GeriBildirim` klasörünü sil. Sonra Steam'de dili eski hâline al.

## Epic sürümü

Biz deneyemedik; bir katkıcı 0.1.10'u kendi Epic kurulumunda yaklaşık bir saat sorunsuz oynadı. `Kur.bat` ile kur. Modlu dosyada oyun
kendiliğinden Türkçe açılır; modsuz dosyalarda Epic uygulamasının dilini Italiano ya da 한국어 yapman gerekir.

Epic'te 19 harita dosyasının boyu Steam'dekinden farklıdır; 0.1.11'den beri `Kur.bat` onları tanır ve sormadan yedekler. Yine de "UYMUYOR"
derse **H** de ve çıkan listeyi bize yaz.

Denersen sonucu [Issue #2](https://github.com/akintolgaa/bioshock-1-tr/issues/2)'ye yaz. Ayrıntı: [`gelistirici/EPIC.md`](gelistirici/EPIC.md).

## Geri bildirim modu (isteğe bağlı)

Oynamak için gerekmez; kötü okunan ya da yanlış çevrilen yeri oyunun içinden bize bildirmeni sağlar. **Tab** o an çalan repliği
"sorunlu" diye işaretler, Türkçe değilse "dublajı eksik" diye. **Esc** menüsünde son replikleri dinleyip not yazabilirsin.

İşaretlerin 10 dakika sonra kendiliğinden bize gider. "Gönder"e basarsan hemen gider, oyunda çalıp işaretlemediğin replikler de yalnız
"çalındı" diye eklenir. Hesap ya da bilgisayar bilgisi gönderilmez. Göndermek istemezsen Esc menüsündeki anahtarı **Kapalı** yap.

Resimli anlatım ve gönderilenlerin tam listesi: [`GERI_BILDIRIM_MODU.md`](GERI_BILDIRIM_MODU.md). Kaynak kodu:
[`gelistirici/mod/`](gelistirici/mod/).

## Güvenlik

Zip'lerdeki tek program modun `DINPUT8.dll`'idir. Başka bir **.exe ya da .dll** çıkıyorsa o dosya bizim değildir. Dosyaların
bağlantıları yalnız bu sayfadadır; SHA-256 özetleri yayın notunda yazar.

## Geliştiriciler ve yapay zekâ asistanları için

Yamanın nasıl çalıştığı, kurulum betikleri ve modun kaynağı [`gelistirici/`](gelistirici/) klasöründe. Sorun için **Issue**, düzeltme için
**Pull Request** aç; önce [`AGENTS.md`](AGENTS.md)'yi oku.

## Lisans

Bu depodaki araçlar MIT lisanslıdır (`LICENSE`). Oyunun kendisi ve asıl dosyaları kendi sahiplerine aittir.
