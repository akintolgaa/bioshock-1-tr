# Geri bildirim modu — kaynak kodu

Yayınlardaki `BioShock_1_Legacy_TR_Dublaj_Altyazi_Mod_*.zip` içindeki `DINPUT8.dll`'in kaynağı. Mod isteğe bağlıdır: oyunda
sorunlu Türkçe repliği işaretleyip bize göndermeyi sağlar; dublajla oynamak için gerekmez. Buradaki kaynak mod sürümü **0.11**'dir; yayın 0.1.10'daki DLL
ile aynı sürüm.

**Yayındaki DLL ile bu kaynağın ilişkisi:** yayındaki DLL, bizim iç kaynak dosyamızdan derlenir; o dosyada bizim kullandığımız sürüme
özgü parçalar da vardır ve derleme bayrağıyla dışarıda kalır. Buradaki dosya aynı kodun o parçalar ve iç notlar çıkarılmış hâlidir;
her yayında bir betikle yeniden üretilir. İkisi aynı otomatik sınamalardan geçer (0.11: 19 koşunun 19'u).

Kısaca ne yapar:

- Oyunun `Build\Final` klasörüne `DINPUT8.dll` adıyla eklenen 32 bit bir **vekil DLL**'dir. Oyun DirectInput'u ondan ister, o da
  isteği Windows'un gerçek `dinput8.dll`'ine aktarır. Oyunun hiçbir dosyası değişmez; DLL'i silince iz kalmaz.
- Oyunun exe'sindeki içe aktarma tablosunda (IAT) birkaç adresi kendi fonksiyonuyla değiştirir: FMOD Ex (hangi replik çalıyor,
  ne zaman kesildi ya da duraklatıldı, Esc menüsü açık mı), Bink (hangi konuşmalı video açık, duraklatıldı mı), DXGI / Direct3D 11 (ekrana çizmek için), birkaç fare/klavye fonksiyonu (pencere açıkken giriş oyuna
  gitmesin). Makine koduna yama yapmaz.
- Pencereyi [Dear ImGui](https://github.com/ocornut/imgui) ile çizer.
- Oyunda: **Tab** o an çalan (ya da son 5 sn içinde biten) repliği "sorunlu" işaretler (3 sn içinde yeniden basınca geri alır).
  Uzun bir kayıt çalarken 1,5 saniyeden daha önce bitmiş kısa bir söz kaydın yerine geçmez. Oyunun yarıda kestiği kayıt da, ondan sonra söylenen sözün yerine geçmez.
  Oyunda Türkçesi olmayan (İngilizce çalan) replik, konuşmalı video ya da harita sesi "dublajı eksik" diye işaretlenir; içinde söz olmayan ses (çığlık, öksürük, boğulma) atlanır. **Esc** menüsünde sağda son dinlenen
  Türkçe replikler görünür (Türkçesini / İngilizcesini çal, sorunlu işaretini koy / kaldır, Gönder); Tab ile fare listeye geçer. "Ayrıntılı panel"de
  sorun etiketi, yanlış okunan kelime ve açıklama eklenebilir; alt satırın başındaki "Kullanıcı:" kutusuna isteyen bir ad yazar.
- Üç konum: Dublaj / Altyazı / Kapalı. Oyunun diline göre açılır, Esc menüsündeki anahtarla değişir (`kip.txt`).
- Oyun açılınca ilk 30 saniye sol üstte tuşları hatırlatan kısa bir yazı görünür (tuş adları sarı kutuda); sonra kaybolur.
- Aynı klasörde `TurkceDublaj_GeriBildirim.ini` yoksa yalnız vekillik yapar, başka hiçbir şey yapmaz.

## Dosyalar

| Dosya | Ne |
|---|---|
| `turkce_dublaj_mod.cpp` | Modun bütün kaynağı (C++ / Win32) |
| `dinput8.def` | DLL'in dışa açtığı adlar (`DirectInput8Create` vb.) |
| `derle.bat` | Derleme betiği; çıktı `derleme\DINPUT8.dll` |

`dinput8.def`'teki `YoneticiSina` / `YoneticiDugme` ve koddaki `YONETICI_SINA` ortam değişkeni yalnız oyunsuz otomatik sınama
içindir; bu değişken tanımlı değilse ikisi de hiçbir şey yapmaz.

## Derleme

1. **Visual Studio 2019 ya da 2022 Build Tools** kur (ya da Visual Studio'nun kendisini): "C++ ile masaüstü geliştirme" iş yükü
   (MSVC x64/x86 derleme araçları + Windows SDK). DLL 32 bittir (x86); `derle.bat` derleyici ortamını kendisi bulur
   (`vcvarsamd64_x86.bat`). Bir "Developer Command Prompt for VS" içinden çalıştırırsan oradaki ortamı kullanır (x86 hedefli olmalı).
2. **ImGui'yi yerleştir.** ImGui depoya kopyalanmadı (üçüncü taraf, MIT lisanslı). Kullanılan sürüm **1.91.9b**:
   <https://github.com/ocornut/imgui/releases/tag/v1.91.9b> (kaynak zip'i) ya da
   `git clone --branch v1.91.9b https://github.com/ocornut/imgui.git`. Şu dosyaları bu klasörün altına koy:

   ```
   ucuncu\imgui\
      imgui.h  imgui.cpp  imgui_draw.cpp  imgui_tables.cpp  imgui_widgets.cpp
      imgui_internal.h  imconfig.h  imstb_rectpack.h  imstb_textedit.h  imstb_truetype.h
      LICENSE.txt
      backends\imgui_impl_dx11.h  backends\imgui_impl_dx11.cpp
   ```

   `imconfig.h` değiştirilmeden kullanılır. (Bütün ImGui klasörünü `ucuncu\imgui` adıyla koymak da olur; yalnız yukarıdakiler derlenir.)
3. `derle.bat`'ı çalıştır. Çıktı: `derleme\DINPUT8.dll`. ImGui'nin nesne dosyaları bir kez derlenir; ImGui'yi değiştirirsen
   `derleme` klasörünü sil.

Derleyici bayrakları `derle.bat`'ta: `/O2 /MT /EHa /utf-8 /W3`, `UNICODE`, `IMGUI_DISABLE_WIN32_DEFAULT_IME_FUNCTIONS`,
`IMGUI_DISABLE_OBSOLETE_FUNCTIONS`. Kaynak UTF-8'dir (`/utf-8` şart).

## Oyuna kurulum

Oyun kapalıyken oyunun klasöründe (içinde `Build` ve `ContentBaked` olan klasör):

```
Build\Final\DINPUT8.dll
Build\Final\TurkceDublaj_GeriBildirim.ini
Build\Final\TurkceDublaj_GeriBildirim\satirlar.tsv      <- replik listesi (yayın zip'iyle gelir)
```

Mod, Türkçe dublaj paketiyle birlikte çalışır: `satirlar.tsv` o paketin sürümlerini taşır, replik sesleri oyunun kendi ses
bankalarından (Türkçesi dublajın `.ita_fsb` dosyalarından, İngilizcesi oyunun `.fsb` dosyalarından) oyunun FMOD'uyla çalınır.
Kaldırmak için iki dosyayı ve `TurkceDublaj_GeriBildirim` klasörünü sil. Klasörde başka bir modun `DINPUT8.dll`'i varsa üstüne yazma.

## Ayar dosyası: `TurkceDublaj_GeriBildirim.ini`

Satır başına `anahtar=değer`. `;`, `#` ya da `[` ile başlayan satırlar yok sayılır.

| Anahtar | Ne | Yoksa |
|---|---|---|
| `veri` | Modun veri klasörü. Göreli yol DLL'in yanından sayılır; klasör yoksa açılır | `TurkceDublaj_GeriBildirim` |
| `isaret_tusu` | İşaret tuşu: `TAB`, `CAPSLOCK`, `` ` `` / `TILDE`, `INSERT`, `HOME`, `DELETE`, `PAGEUP`, `PAGEDOWN`, `BACKSPACE`, `MOUSE4`, `MOUSE5`, `NUMPAD0`, `NUMPAD5`, `RCTRL`, `RALT`, tek harf/rakam (`A`–`Z`, `0`–`9`), `F1`–`F12` ya da onaltılık tuş kodu (`0x..`) | `Tab` |
| `gonder` | Raporların gönderileceği sunucu adresi (yayındaki ayar dosyasında yazılı) | **hiçbir şey gönderilmez** |
| `paket` | Rapora yazılan dublaj paketi adı (sunucu hangi paketle oynandığını ayırır) | `?` |
| `epic_dil` | Epic sürümünde zorlanacak dil yuvası: `ita` (dublaj), `kor` (yalnız altyazı) ya da `kapali` | Epic'te kurulu pakete göre otomatik (`it` / `ko`) |

Eşittirsiz tek bir satır da veri klasörü sayılır (eski biçim).

`Kur.bat` yeni sürümü kurarken oyuncunun bu dosyada yaptığı değişiklikleri korur, yalnız `paket` satırını yeniler.

Veri klasöründeki dosyalar:

| Dosya | Ne |
|---|---|
| `satirlar.tsv` | Replik listesi (yalnız okunur). `S` replik (8. alanı `1` ise oyunda altyazısı yoktur, metin yalnız sesin dökümüdür: Altyazı konumunda değerlendirilmez), `V` o repliğin sürümü, `H` haritaya gömülü sesin özeti, `N` içinde söz olmayan ses |
| `kararlar.tsv` | Oyuncunun işaretleri ve notları (yalnız sonuna eklenir; aynı replik için son satır geçerli) |
| `gonderildi.txt` | `kararlar.tsv`'nin ne kadarının gönderildiği (bayt). Önce `gonderildi.tmp`'ye yazılır, sonra yerine taşınır |
| `kip.txt` | Esc menüsündeki anahtarla seçilen kip ve o anki oyun dili (`altyazi<TAB>koreana`); oyunun dili değişirse yok sayılır |
| `gunluk.txt` | Modun günlüğü (sorun ararken) |

**Günlük (`gunluk.txt`).** Yalnız modun kendi olayları yazılır: açılış satırı (mod sürümü, işaret tuşu, gönderim açık mı), hangi
kancaların kurulduğu, replik listesinin boyu, oyunun açtığı ilk 60 ses bankasının yolu (oyun tam yol verirse oyunun kurulu olduğu
klasör de görünür), çalan seslerin adları, oyunun kendi penceresinin sınıfı, oyunun kaç ses kanalını duraklattığı, menünün açılıp
kapanması ("oyun önde mi" bilgisiyle), konan / kaldırılan işaretler, gönderimin sonucu, oyunun dili ve modun kipi, açılan konuşmalı videoların adı ve menü sinyalleri. Başka uygulamaların pencere başlığı ya
da pencere sınıfı günlüğe **yazılmaz**. (0.4 ve öncesi yazıyordu: oyundan başka bir pencereye geçildiğinde öndeki pencerenin
sınıfı ve başlığı günlüğe düşüyordu. Eski bir sürümden kalma `gunluk.txt`'yi birine göndermeden önce buna bak ya da dosyayı sil;
mod yenisini açar.)

**Oyunun dili** Steam'in bu oyuna ait kayıt dosyasından (`steamapps\appmanifest_*.acf`) okunur: yalnız dil değeri alınır, Steam'in dosyasına yazılmaz,
dil sunucuya gönderilmez.

Rastgele oyuncu numarası `%LOCALAPPDATA%\TurkceDublaj\oyuncu.txt`'de tutulur (orası açılamazsa veri klasöründe). "Kullanıcı:" kutusuna
yazılan ad aynı yerde `isim.txt`'dedir; kutu boşaltılınca dosya silinir.

## Ağ: ne gönderilir

Yalnız `gonder=` adresi varsa. Mod başka hiçbir yere bağlanmaz.

- **Nasıl:** WinHTTP ile `POST` (adres `https://` ise TLS), `Content-Type: text/plain; charset=utf-8`, istemci adı
  `TurkceDublaj-GeriBildirim`. Yönlendirme izlenmez; 200 ya da 302 yanıtı "alındı" sayılır. 200 yanıtının içindeki
  `"alinan"` / `"reddedilen"` sayıları okunur ve menüde "Gönder"in sonucu olarak gösterilir (kaç satır alındı, kaç satır
  reddedildi). Reddedilen satır varsa sayılar günlüğe de yazılır; `"nedenler"` alanı **yalnız günlüğe** yazılır (ilk 120
  karakteri), ekranda gösterilmez.
- **Ne zaman:** her 60 saniyede bir bakılır; bir satır ancak 10 dakika eskiyince gider (yanlış işareti geri alma fırsatı).
  Menüdeki "Gönder" ya da paneldeki "Hepsini gönder" beklemeyi atlar. Gönderilemezse (internet yok) sonra yeniden denenir;
  aynı satır ikinci kez gönderilmez.
- **Çok satır birikmişse:** satırlar sırayla, en çok 250 satırlık ve yaklaşık 60 KB'lık istekler hâlinde gider (sunucu bir istekte en çok 300 satır
  ve 64 KB alır). Giden parça hemen `gonderildi.txt`'ye yazılır; bağlantı koparsa sonraki deneme kaldığı yerden sürer.
- **Gövde:**

  ```
  oyun<TAB>bs1
  oyuncu<TAB>r + 16 onaltılık hane (rastgele, bir kez üretilir)
  mod<TAB>0.11
  paket<TAB><ayar dosyasındaki paket>
  ad<TAB><"Kullanıcı:" kutusundaki ad>        (yalnız yazıldıysa; boşsa bu satır hiç yoktur)
  ---
  <kararlar.tsv'nin henüz gönderilmemiş satırları>
  ```

  Her satır (sekmeyle ayrılmış): yerel saat (`YYYY-MM-DD HH:MM:SS`), ses adı (oyunun replik dosyasının adı), tür, sürüm numarası,
  sorun etiketleri, işaretlenen kelimeler (`sıra:kelime`), oyuncunun yazdığı not, `0`. Türler: `isaret` / `isaret_geri`
  (sorunlu işareti kondu / kalktı), `eksik` / `eksik_geri` ("dublajı eksik" işareti; sürüm 0), `rapor` (etiket + kelime + notun son hâli),
  `calindi` (oyunda en az yarısı çaldı, sorun bildirilmedi). `calindi` yalnız "Gönder" ya da "Hepsini gönder"e basılınca yazılır; mod sesin
  iyi olduğunu söylemez, yalnız çaldığını bildirir. 0.10 ve öncesinde bu kaydın adı `iyi`ydi; eski kayıtlar tanınır.
- **Gönderilmeyen:** hesap (Steam vb.) ve hesap adı, bilgisayar bilgisi, dosya yolu. Ad yalnız oyuncu kutuya kendisi yazarsa gider. Oyuncu numarası `BCryptGenRandom` ile üretilen
  rastgele bir sayıdır; hiçbir hesaba ya da makineye bağlı değildir.

## Lisans

Modun kodu deponun lisansıyla (MIT, kök klasördeki `LICENSE`). Dear ImGui © Omar Cornut, MIT lisansı (`ucuncu\imgui\LICENSE.txt`).
