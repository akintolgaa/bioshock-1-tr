# Epic sürümü: bilinenler, açık sorular, toplanacak bilgiler

Yama yalnız Steam sürümünde sınandı. Epic kurulumunda iki sorun bildirildi: oyunu Türkçe yuvada açmak zor ve geri bildirim
modu çalışmıyor. Bu belge, Epic kurulumu olan birinin (ya da yapay zekâ asistanının) bize yardım edebilmesi için yazıldı.
Önce `../AGENTS.md`'deki kurallara bak: değiştirmeden önce sor, kişisel bilgiyi ve jetonları sil, oyun dosyası paylaşma.

## Bilinenler (bir Epic kurulumunda denendi)

| Denenen | Sonuç |
|---|---|
| Oyunun ayar dosyası: `%APPDATA%\My Games\Bioshock Epic HD\Bioshock\Bioshock.ini` | Var. Steam'deki yeri başka: `%APPDATA%\BioshockHD\Bioshock\` |
| Ayar dosyasında `[Engine.Engine] Language=ita` | Etkisiz, oyun İngilizce açıldı |
| Epic'te oyuna ek argüman: `-epiclocale=it` | Etkisiz, oyun İngilizce açıldı |
| Epic uygulamasının dili Italiano | Oyun İtalyanca yuvada açıldı |
| Ayar dosyasında `[ShockGame.ShockUserSettings] OfflineLocale=` | Epic'te **denenmedi** (Steam'de etkisiz) |
| Geri bildirim modu | "Çalışmadı" diye bildirildi; günlük dosyası alınamadı, sebebi bilinmiyor |
| Son durum (Aralık 2026) | Aynı kurulumda, kullanıcının kendi yaptığı düzeltmeyle oyunun Epic uygulamasının dili değişmeden Türkçe açıldığı ve modun çalıştığı bildirildi. Düzeltme Pull Request olarak bekleniyor; gelene kadar yukarıdaki satırlar geçerli |

Not: İtalyanca yuvada açılışın ilk dakikaları (uçak videosu, batisfer konuşması) henüz Türkçe değil, İtalyanca duyulur.
Dublajın çalışıp çalışmadığını batisferden çıktıktan sonraki konuşmalarla değerlendir.

## Açık sorular

1. Epic'in `BioshockHD.exe`'si Steam'dekiyle aynı mı? Sürüm (`Build\Final\Version.ini` → `ChangeNumber`), boyut, SHA-256.
   Steam: ChangeNumber 29852.
2. Epic sürümü dili tam olarak nereden okuyor? Epic oyunu başlatırken komut satırına ne veriyor?
3. Epic uygulamasının dilini değiştirmeden oyunu İtalyanca ya da Korece yuvada açmanın yolu var mı?
4. Geri bildirim modu neden çalışmıyor? `DINPUT8.dll` yükleniyor mu, kancalar tutuyor mu?
5. Dosya düzeni Steam'le aynı mı (`Build\Final`, `ContentBaked\pc`, dil dosyaları)?

## Toplanacak bilgiler (salt okuma)

Oyunun klasörüne `<OYUN>` diyelim: içinde `Build` ve `ContentBaked` olan klasör.

1. **Sürüm:** `<OYUN>\Build\Final\Version.ini` içeriği; `Get-FileHash <OYUN>\Build\Final\BioshockHD.exe -Algorithm SHA256`
   ve dosya boyutu.
2. **Dil dosyaları:**
   - `<OYUN>\ContentBaked\pc\Localized*.lbf` listesi
   - `ContentBaked\pc\Sounds_Windows\` içinde adında `ita` ve `kor` geçen dosya sayısı
   - `ContentBaked\pc\Maps\*_ita.bsm` ve `*_kor.bsm` sayısı
3. **Ayar dosyası:** yalnız şu satırlar (dosyanın tamamını değil):
   - `[Engine.Engine]` bölümündeki `Language=`
   - `[ShockGame.ShockUserSettings]` bölümündeki `OfflineLocale=`
   - `[Languages]` bölümü
4. **Başlatma argümanları:** oyun Epic'ten açıkken:
   `Get-CimInstance Win32_Process -Filter "Name='BioshockHD.exe'" | Select-Object ExecutablePath, CommandLine`.
   **`-AUTH_*`, `-epicusername`, `-epicuserid` ve benzeri değerleri sil.** Bizi ilgilendiren dil ve yerel ayarla ilgili
   argümanlar, ör. `-epiclocale=…`.
5. **Exe'nin içe aktardıkları** (modun kancaları için): `dumpbin /imports BioshockHD.exe` ya da Python `pefile` ile kontrol
   edilecekler:
   - `fmodex.dll`'den `?playSound@System@FMOD@@…`, `?createStream@System@FMOD@@…`, `?getName@Sound@FMOD@@…` ad ile mi
     alınıyor?
   - `dinput8.dll` içe aktarılıyor mu?
   - `dxgi.dll` gecikmeli içe aktarmada mı?
   - `bink2w32.dll` var mı?

   Steam exe'sinde hepsi ad ile alınıyor, `dxgi.dll` gecikmeli içe aktarmada.
6. **Mod kuruluysa:** `<OYUN>\Build\Final\TurkceDublaj_GeriBildirim\gunluk.txt` dosyasının ilk 40 satırı. **0.1.1 ve öncesinde `menu sinyali … (on plan: '…' '…')` satırları oyun arka plandayken öndeki başka uygulamanın pencere başlığını içerir: bu satırları paylaşmadan önce sil.** (Sonraki sürümde bu bilgi günlüğe yazılmıyor.) Dosya ya da
   klasör hiç yoksa, mod hiç yüklenmemiş demektir; bunu yaz.

## Kullanıcının onayıyla denenebilecek

Her denemeden önce dosyanın yedeğini al, sonra eski hâline döndür.

- **A:** Epic uygulaması İngilizce iken ayar dosyasında `OfflineLocale=chn` yap, oyunu Epic'ten aç. Menüler Çince gelirse
  bu satır dili belirliyor demektir (Türkçe için `ita`). İngilizce gelirse etkisiz.
- **B:** Mod çalışmıyorsa oyunu bir kez açıp ana menüde kapat, sonra 6. maddedeki günlüğü oku.

## Rapor

GitHub'da yeni Issue aç, "Epic raporu" şablonunu seç. Ya da raporu düz metin olarak kullanıcıya ver, o bize iletir.
Düzeltmen varsa (ör. `Kur.bat`'ın Epic'i tanıması, modun Epic exe'sinde kancalanması) Pull Request gönder. Depoya doğrudan
`git push` yapılamaz; çatal açıp Pull Request göndermenin adımları `../AGENTS.md`'de ("Düzeltme gönderme").
`gelistirici/kurulum/` ve `gelistirici/mod/` altındaki dosyalar düzenlenebilir; biz kendi derleme düzenimize aktarırız.
