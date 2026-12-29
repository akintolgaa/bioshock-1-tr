# Epic sürümü: durum, bilinenler, açık kalanlar

**Durum (son yayın 0.1.12):** `Kur.bat` Epic kurulumunu tanır ve dosyaları doğru klasöre koyar. Geri bildirim modu kuruluyken oyun,
Epic uygulamasının dili değişmeden Türkçe açılır. Bulgular ve düzeltme bir katkıcıdan geldi (Issue #2, Pull Request #1).

Elimizde Epic kurulumu yok. **Bir katkıcı yayındaki 0.1.10'u** (mod dahil) kendi Epic kurulumunda yaklaşık bir saat oynadı: menü, video,
dublaj ve mod sorunsuz. İlerideki haritalar, 0.1.11 ve 0.1.12 Epic'te henüz denenmedi.
Epic'te son yayını (0.1.12) denersen sonucu Issue #2'ye yaz ("Açık kalanlar" 1. madde).

Önce `../AGENTS.md`'deki kurallara bak: değiştirmeden önce sor, kişisel bilgiyi ve jetonları sil, oyun dosyası paylaşma.

## Bilinenler (bir Epic kurulumunda ölçüldü, Issue #2)

| Konu | Bulgu |
|---|---|
| Oyunun çalıştığı klasör | `Build\FinalEpic\BioshockHD.exe`. Temiz kurulumda `Build\Final` klasörü yok |
| Sürüm dosyası | `Build\FinalEpic\Version.ini`: `Config=FinalEpic`, `ChangeNumber=29846` (Steam: 29852) |
| Exe | 26483480 bayt, SHA-256 `E82A5085B0A553973C763F3716EC4CBF3B2CADA9D908CEDA577D3752C093A3AB` |
| İçerik dosyaları | Akış, video ve arayüz dosyalarının boyu Steam v1.0.29852 ile aynı. 19 `*_ita.bsm` harita dosyasının boyu farklı (nedeni bilinmiyor); 0.1.10 ve öncesinde `Kur.bat` bunlara "UYMUYOR" der |
| Dil seçimi | Oyun komut satırında soldan **ilk** `-epiclocale=` değerini okur. Bulursa `-language=` atlanır; bulamazsa `-language=` aranır |
| Kabul edilen değerler | İtalyanca: `ITA`, `IT`, `IT-IT`. Korece: `KOR`, `KO`, `KO-KR`, `KO_KR` |
| Epic uygulaması | Oyunu `-epiclocale=<uygulamanın dili>` ile başlatır (ör. `tr`). Sonradan eklenen `-epiclocale=it` bu yüzden okunmaz |
| Ayar dosyası | `%APPDATA%\My Games\Bioshock Epic HD\Bioshock\Bioshock.ini`. `Language=` ve `OfflineLocale=` dil seçiminde kullanılmıyor |
| İçe aktarmalar | `DINPUT8`, `fmodex` (65 işlev), `d3d11`, `user32`, `bink2w32`, `EOSSDK-Win32-Shipping.dll` ad ile; `dxgi` gecikmeli |
| Mod neden çalışmıyordu | 0.1.3 ve öncesinde `Kur.bat` modu `Build\Final` klasörüne koyuyordu; Epic oyunu oradan çalıştırmaz, DLL hiç yüklenmiyordu |

Not: 0.1.7 ile açılışın ilk dakikaları da (uçak videosu, batisfer konuşması) Türkçe. Dublajın çalışıp çalışmadığı açılış
videosundan itibaren anlaşılır; o bölüm İtalyanca duyuluyorsa dosyalar yerine konmamıştır.

## Yama Epic'te ne yapıyor (0.1.4 ve sonrası)

- **`Kur.bat`:** `Build\Final\BioshockHD.exe` yoksa ve `Build\FinalEpic\BioshockHD.exe` varsa kurulumu Epic sayar.
  - Paketteki `Build\Final\…` yolları `Build\FinalEpic\…` olur; yedekler de aynı yola alınır. `Kaldir.bat` yedek ağacından
    çalıştığı için aynı yere geri koyar.
  - Yapı numarası farkı (29846) için uyarı vermez; her dosya yine tek tek boy denetiminden geçer.
  - 0.1.11'den beri 19 haritanın Epic'teki boyunu da tanır (`liste.txt` içindeki `#epic ad|boy` satırları) ve asıllarını yedekler. Haritaların
    yerine Steam dosyalarından yapılmış Türkçe haritalar konur.
- **Geri bildirim modu:** Epic'te (`EOSSDK-Win32-Shipping.dll` yüklü ya da oyunun klasöründe `.egstore` var) `GetCommandLineA`
  çağrısını kancalar ve `-epiclocale=` değerlerini değiştirir; hiç yoksa sona ekler.
  - `TR_Dublaj` kuruluysa `it`, yalnız `TR_Altyazi` kuruluysa `ko`.
  - Ayar: modun `.ini` dosyasında `epic_dil=ita`, `epic_dil=kor` ya da `epic_dil=kapali`.
  - Komut satırı günlüğe yazılmaz (içinde Epic jetonları var). Steam'de kanca kurulmaz.
- **Mod kurulu değilse:** dil yalnız Epic uygulamasından seçilir: Ayarlar > Dil > Italiano (dublaj) ya da 한국어 (yalnız altyazı).

## Açık kalanlar

1. **Son yayının (0.1.12) Epic'te denenmesi.** Özellikle `Kur.bat`'ın artık "UYMUYOR" demediği ve ilerideki haritalar. Modlu dosyayı `Kur.bat` ile kur, oyunu Epic'ten aç. Bize gereken:
   - `Kur.bat`'ın çıktısı (kişisel yolları `<OYUN>` diye yaz),
   - `<OYUN>\Build\FinalEpic\TurkceDublaj_GeriBildirim\gunluk.txt` dosyasının ilk 40 satırı. Beklenen satır:
     `epic dil yonlendirmesi: it (GetCommandLineA=1)`.
   - Oyun Türkçe açıldı mı, Tab ve Esc listesi çalışıyor mu.
2. **Eski kurulum kalıntısı.** 0.1.3 ve öncesi Epic'te `Build\Final` klasörünü açıp modu oraya koydu. Zararsızdır (oyun oradan
   çalışmaz); `Kaldir.bat` siler. Yeni `Kur.bat`'ın bu kalıntıyla doğru davrandığı Epic'te denenmedi.
3. **Modsuz kurulumda dil.** Mod yokken oyunu Epic uygulamasının dilini değiştirmeden Türkçe açmanın yolu yok.

## Toplanacak bilgiler (salt okuma)

Oyunun klasörüne `<OYUN>` diyelim: içinde `Build` ve `ContentBaked` olan klasör.

1. **Sürüm:** `<OYUN>\Build\FinalEpic\Version.ini` içeriği; `Get-FileHash <OYUN>\Build\FinalEpic\BioshockHD.exe -Algorithm SHA256`
   ve dosya boyutu. Yukarıdaki tablodan farklıysa yaz.
2. **Başlatma argümanları:** oyun Epic'ten açıkken:
   `Get-CimInstance Win32_Process -Filter "Name='BioshockHD.exe'" | Select-Object ExecutablePath, CommandLine`.
   **`-AUTH_*`, `-epicusername`, `-epicuserid` ve benzeri değerleri sil.** Bizi ilgilendiren dil ve yerel ayarla ilgili
   argümanlar, ör. `-epiclocale=…`.
3. **Mod günlüğü:** `<OYUN>\Build\FinalEpic\TurkceDublaj_GeriBildirim\gunluk.txt` dosyasının ilk 40 satırı. Klasör hiç yoksa
   mod hiç yüklenmemiş demektir; bunu yaz. **0.1.1 ve öncesinin günlüğünde `menu sinyali … (on plan: '…' '…')` satırları
   öndeki başka uygulamanın pencere başlığını içerir; o satırları sil.**

## Rapor

GitHub'da yeni Issue aç, "Epic raporu" şablonunu seç, ya da Issue #2'ye yorum yaz. Düzeltmen varsa Pull Request gönder.
Depoya doğrudan `git push` yapılamaz; çatal açıp Pull Request göndermenin adımları `../AGENTS.md`'de ("Düzeltme gönderme").
`gelistirici/kurulum/` ve `gelistirici/mod/` altındaki dosyalar düzenlenebilir; biz kendi derleme düzenimize aktarırız.
