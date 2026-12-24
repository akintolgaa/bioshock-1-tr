# Yamanın teknik yapısı

Bu belge yamanın nasıl çalıştığını ve şimdiye kadar **ölçerek** öğrendiklerimizi anlatır. Ölçülmemiş şeyler "bilinmiyor"
diye geçer. Bütün ölçümler Steam sürümünde yapıldı; Epic için bkz. `EPIC.md`.

## Oyun

| | |
|---|---|
| Ad | BioShock Remastered (Steam: "BioShock: Legacy Sürümü" / *Legacy Edition*), Steam uygulama no 409710 |
| Sürüm | v1.0.29852: `Build\Final\Version.ini` içinde `ChangeNumber=29852`; Steam yapı no 27327739 |
| Çalışan dosya | `Build\Final\BioshockHD.exe` (32 bit) |
| Altyapı | Unreal tabanlı motor; ses FMOD Ex (`fmodex.dll`); video Bink 2 (`bink2w32.dll`); menüler Flash (`.swf`) |
| İçerik | `ContentBaked\pc\` |

## Oyun dili nereden geliyor

- **Steam:** oyun açılışta dili Steam'den sorar ve Steam dilini kendi koduna çevirir (`italian` → `ita`, `koreana` → `kor`).
  Oyunun tanıdığı dokuz dil: `int` (İngilizce), `fra`, `deu`, `ita`, `esp`, `jpn`, `chn`, `cht`, `kor`. Türkçe yok.
- Steam'de **etkisiz** olduğu ölçülenler:
  - Ayar dosyasında (`%APPDATA%\BioshockHD\Bioshock\Bioshock.ini`) `[Engine.Engine] Language=`.
  - Aynı dosyada `[ShockGame.ShockUserSettings] OfflineLocale=`.
  - Steam başlatma seçeneği `LANGUAGE=deu`: oyun açılırken çöktü (BioshockHD.exe, 0xc0000005).
- **Epic:** dil Epic uygulamasının dilinden gelir. Ayrıntı `EPIC.md`'de.

## Neden İtalyanca ve Korece yuvası

- **İtalyanca:** her konuşmanın İtalyanca sesi var. Bütün ses bankalarını Türkçe olanlarla değiştirince oyunun tamamı Türkçe
  dublajlı olur.
- **Korece:** Korecede ses yok, oyun İngilizce sesle Korece yazı gösteriyor. Yazıları Türkçe yapınca "Türkçe altyazı +
  İngilizce ses" elde edilir.
- İki yuva birbirinden bağımsız. İkisi birlikte kurulabilir; oyuncu Steam dilini değiştirerek dublajı açıp kapatır.

## Yuvaya özgü dosyalar (`ContentBaked\pc\`)

| Dosya | İçinde | Yamada |
|---|---|---|
| `Localized<dil>.lbf` | bütün metinler (UTF-16 INI kayıtları: `Engine.<dil>`, `Gui.<dil>`, …) | Türkçe metin |
| `Sounds_Windows\*.<dil>_fsb` | konuşma bankaları (FMOD FSB) | Türkçe ses. Türkçesi olmayan replik İngilizce kalır: bankalar İngilizce bankanın üstüne kurulur |
| `Maps\<harita>_<dil>.bsm` | haritaya gömülü yerelleştirilmiş sesler (ör. batisfer konuşması) | Türkçe ses; Türkçesi olmayan İngilizce kalır: haritalar İngilizce (`_int`) haritanın üstüne kurulur (0.1.7) |
| `BinkMovies\*_<DIL>.bik/.srt` | dile özgü videolar ve altyazılar | yasal uyarı ekranı İngilizce; yönetmen yorumu altyazıları (10 `DC_*_ITA.srt`) Türkçe (0.1.7) |
| `BinkMovies\` çok izli videolar | tek dosyada 6 dil izi: en, fr, it, de, es, ja | İtalyanca izine Türkçe ses konur; Türkçesi yoksa İngilizce iz (0.1.7) |
| `FlashMovies\*.swf` | menüler; **bütün dillerde ortak** | yazı tiplerine Türkçe harfler eklenir |
| `FlashMovies\*.gsc` | yazı tipi önbellekleri | 0 bayt yapılır, oyun yeniden üretir |

**Çok izli videolar:** PlaneSequence, SavedGatherers, HarvestedGatherers, WouldYouKindly ve 11 Plasmid*Training videosunda
6 dilin sesi tek dosyada. Oyun izi açılışta `BinkSetSoundTrack` ile seçer. Ölçüm (Steam, İtalyanca):
`PlaneSequence.bik` açıldı, iz 2 (İtalyanca) seçildi. Ayrı duran `PlaneSequence_ita.bik` hiç açılmadı.

**Türkçe sesli 18 video (0.1.7):** yukarıdaki 15 video, `WouldYouKindly4x3` ve Ekstralar menüsündeki `AddContent2` (Steinman)
ile `AddContent3` (Cohen). İtalyanca izi İngilizce olanlar: `AddContent1`, `attractMovie`.

## Paket yapısı

Her zip'te bir ya da birkaç `TR_*` klasörü var: `TR_Altyazi`, `TR_Dublaj`, `TR_Mod`.

```
TR_Dublaj\
   dosyalar\      oyunun klasörüne göre yollarla yeni dosyalar (ContentBaked\..., Build\...)
   liste.txt      dosya listesi + başlık satırları
   paket.json     sürüm, kaynak, her dosyanın SHA-256'sı
   Kur.bat        kurulum yardımcısı (her klasörde aynı dosya)
   Kaldir.bat
   OKU.txt
```

`liste.txt`:
- Satır biçimi: `göreli yol|asıl boy|yeni boy|işlem`. Asıl boy `-` ise dosya oyunda yok, eklenir.
- Başlık satırları:

| Satır | Anlamı |
|---|---|
| `#bilgi` | ekranda gösterilen ad |
| `#surum` | paket sürümü |
| `#adet` | paketteki dosya sayısı |
| `#ozet` | paketin içerik özeti: aynı numarayla yeniden yayınlanan paketi `Kur.bat` bundan tanır |
| `#oyun` | uyumlu oyun sürümü |
| `#ortak` | altyazı ile dublajın ortak dosya kuşağı: aynı kuşak = ortak dosyalar birebir aynı, birlikte kurulabilir |
| `#gerekir <klasör> <en düşük sürüm>` | ör. mod, dublajı gerektirir |
| `#gerekli <yol>` | yuvanın oyunda bulunması gereken dil dosyası; yoksa oyun o dilde açılmaz, `Kur.bat` kurmaz |
| `#son` | listenin son satırı; yoksa liste yarım sayılır, `Kur.bat` hiçbir şeye dokunmadan durur |

`Kur.bat` (`kurulum/Kur.bat`):
- Oyunun klasöründe bulduğu bütün `TR_*` klasörlerini sırayla denetler ve kurar.
- Asılları `TR_yedek\`e aynı göreli yolla alır. Oyunda olmayan, yamayla eklenen dosyaları `.TR_eklendi` işaretiyle kaydeder.
- Kurulum kaydı `TR_yedek\_kurulu\<Paket>.txt`'ye, dil ayarı yedekleri `_dil\` ve `_dil_kullanici\` klasörlerine gider.
- Modun ayar dosyası oyuncunundur: yeni sürüm kurulurken yalnız `paket=` satırı yenilenir.
- `Kaldir.bat` hepsini geri koyar.

## Geri bildirim modu (`mod/`)

- **Nasıl yüklenir:** `Build\Final\DINPUT8.dll` bir vekildir. Oyun DirectInput'u yüklerken bizimki yüklenir, çağrıları
  sistemin asıl `dinput8.dll`'ine iletir.
- **Neleri kancalar:** `BioshockHD.exe`'nin içe aktarma tablosundaki (IAT) işlevleri:
  - FMOD (`fmodex.dll`): hangi replik çalıyor
  - DXGI/D3D11: oyun içi pencereyi çizmek için. DXGI gecikmeli yükleniyor, ayrı tablodan kancalanır.
  - `user32`: klavye ve fare
- **Ayar dosyası:** `Build\Final\TurkceDublaj_GeriBildirim.ini`. Yoksa mod hiçbir şey yapmaz, yalnız vekil olarak çalışır.
- **Günlük:** `Build\Final\TurkceDublaj_GeriBildirim\gunluk.txt`. `kancalar…` satırlarında her kancanın tutup tutmadığı yazar
  (1 = tuttu). Başka bir exe'de (ör. Epic) bir işlev farklı biçimde içe aktarılıyorsa ilgili kanca 0 görünür.
- Derleme ve ağ davranışı: `mod/BENIOKU.md`.
