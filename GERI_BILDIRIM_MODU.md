# Geri bildirim modu

Oyunun içinden sorunlu bir repliği ya da altyazıyı işaretleyip bize göndermeni sağlar. İsteğe bağlıdır, oynamak için gerekmez.
`BioShock_1_Legacy_TR_Dublaj_Altyazi_Mod` dosyasıyla gelir.

## Oynarken: Tab

O an çalan (ya da az önce biten) repliği işaretler. 3 saniye içinde yeniden basarsan geri alır.

- Replik Türkçe çaldıysa **"sorunlu"**, Türkçesi yoksa **"dublajı eksik"** diye işaretlenir.
- Çığlık, öksürük, boğulma gibi söz içermeyen sesler işaretlenmez.

![Tab ile işaretlenen replik: altyazının üstünde "Sorunlu olarak işaretlendi" bildirimi](resimler/mod_tab_isaret.png)

## Esc menüsünde: son replikler

Oyunun menüsü açıkken sağ üstte son 8 replik görünür. Fareyi listeye almak için **Tab**'a, oyunun menüsüne dönmek için **Esc**'e bas.

- **▶** Türkçesini, **EN** İngilizcesini çalar.
- **✓ / ×** işareti kaldırır ya da koyar. ✓ yalnız "sorun bildirilmedi" demektir. Türkçesi olmayan replikte onun yerinde **[eksik]** durur.
- Repliğin yazısına basınca ayrıntılı panel açılır.
- **Gönder** listede görünenleri beklemeden yollar.

![Esc menüsünde sağ üstte modun listesi: son dinlenen replikler, ▶ ve EN düğmeleri, işaret, Ayrıntılı panel ve Gönder](resimler/mod_esc_menusu.png)

## Ayrıntılı panel

- **"Duyduğun replikler"** sekmesi oyunda duyduklarını, **"Bütün replikler"** sekmesi oyunun hepsini gösterir (aramalı).
  İkincisi henüz duymadıklarını da gösterir, sürprizi bozabilir.
- Her replikte Türkçe ve İngilizce metin, dinleme düğmeleri ve "Sorunlu" düğmesi vardır. Sorunun türünü (dublaj mı, metin mi) seçebilir,
  yanlış okunan kelimeye basıp işaretleyebilir, açıklama yazabilirsin.
- **"Kullanıcı:"** kutusuna istersen bir ad yaz; bildirimin kimden geldiğini biliriz. Boş kalabilir.
- **"Hepsini gönder"** bekleyen bütün kayıtlarını hemen yollar.

![Ayrıntılı panel: solda duyulan replikler, sağda seçili repliğin Türkçe ve İngilizce metni, Sorunlu, Dublaj sorunlu / Metin sorunlu ve not alanı](resimler/mod_ayrintili_panel.png)

## Üç konum

Esc menüsünde, listenin altındaki anahtarla seçilir ve hatırlanır. Mod oyunun diline göre açılır: Italiano'da Dublaj, Korecede Altyazı.

| Konum | Ne değerlendirilir |
|---|---|
| Dublaj | Türkçe ses ve altyazı |
| Altyazı | Yalnız Türkçe altyazı (ses İngilizce çalarken) |
| Kapalı | Mod kapanır: hiçbir şey göstermez, kaydetmez, göndermez |

Yalnız altyazıyı değerlendirmek için modlu dosyayı kur, `Yalniz_Altyazi` dosyasındaki `TR_Altyazi` klasörünü de oyunun klasörüne koyup
`Kur.bat`'ı yeniden çalıştır, Steam'de 한국어 (Korece) seç.

## Ne gönderilir, ne zaman

| | |
|---|---|
| **İşaretlerin** | 10 dakika sonra kendiliğinden gider (geri alma fırsatı). "Gönder" ya da "Hepsini gönder" beklemeden yollar. |
| **"Çalındı" kaydı** | Yalnız "Gönder" ya da "Hepsini gönder"e basarsan: oyunda en az yarısı çalmış, sorun bildirmediğin replikler "çalındı" diye yazılır. Çalmamış replik gönderilmez. |
| **Her kayıtta** | Repliğin adı ve sürümü, işaretin, sorunun türü, işaretlediğin kelime, notun, bilgisayarının saati, mod ile paketin sürümü. |
| **Kimden** | Rastgele bir oyuncu numarası. "Kullanıcı:" kutusuna ad yazdıysan o da. |
| **Gönderilmeyen** | Steam ya da Epic hesabı, bilgisayar bilgisi, dosya yolları. |
| **İnternet adresin** | Saklanmaz. Günlük gönderim sınırı için yalnız gizli anahtarla alınmış özeti tutulur. |

Hiçbir şey gönderilmesin istersen anahtarı **Kapalı** yap ya da modsuz dosyayı kur. Kaynak kodu ve gönderilen paketin tam biçimi:
[`gelistirici/mod/`](gelistirici/mod/).

## Elle kurulum ve kaldırma

- Kurmak için önce dublajı ya da altyazıyı kur, sonra `TR_Mod\dosyalar` klasörünün içindeki `Build` klasörünü oyunun klasörüne kopyala.
  Oyunda başka bir modun `DINPUT8.dll`'i varsa üstüne yazma.
- Kaldırmak için `Build\Final\DINPUT8.dll` ve `Build\Final\TurkceDublaj_GeriBildirim.ini` dosyalarını, `Build\Final` içindeki
  `TurkceDublaj_GeriBildirim` klasörünü sil. `Kur.bat` ile kurduysan `Kaldir.bat` modu kaldırır; işaretlerin ve notların bu klasörde
  kalır, istemezsen klasörü elle sil.
- Epic'te klasör `Build\FinalEpic`'tir; orada `Kur.bat` kullan.
