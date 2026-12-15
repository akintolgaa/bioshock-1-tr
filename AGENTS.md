# Yapay zekâ asistanları için talimatlar (AGENTS.md)

> **English summary:** Turkish subtitle + Turkish dub patch for *BioShock Remastered* (Steam: *BioShock: Legacy Edition*,
> app 409710, game v1.0.29852). It hijacks two language slots: **Italian = Turkish dub + subtitles**, **Korean = Turkish
> subtitles, English audio**. Tested **only on Steam**. We need help with the **Epic Games Store** version: read
> `gelistirici/EPIC.md`, collect the listed facts (read-only, redact personal data and `-AUTH_*` tokens), and report them as a
> GitHub **Issue**; send fixes as a **Pull Request**. Docs are in Turkish; answer the user in their language.

Bu depo BioShock Remastered (Steam'de "BioShock: Legacy Sürümü") için Türkçe altyazı ve Türkçe dublaj yamasının yayın
yeridir. Kullanıcın seni bu depoyu incelemen için getirdiyse, büyük olasılıkla **Epic sürümünde** yamanın neden çalışmadığını
bulmamıza yardım edeceksin. Önce bu dosyayı, sonra `gelistirici/TEKNIK.md` ve `gelistirici/EPIC.md`'yi oku.

## Depoda ne var

| Yol | Ne |
|---|---|
| `README.md` | Oyuncu için kurulum anlatımı (yalnız Steam) |
| `gelistirici/TEKNIK.md` | Yamanın nasıl çalıştığı: dil yuvaları, dosya türleri, paket yapısı, ölçülmüş gerçekler |
| `gelistirici/EPIC.md` | Epic sürümü için bilinenler, açık sorular, toplanacak bilgiler, rapor biçimi |
| `gelistirici/kurulum/` | Kurulum yardımcısı `Kur.bat` / `Kaldir.bat`: zip'lerdekinin güncel hâli (asıllarını bizim derleme düzenimiz üretir) |
| `gelistirici/mod/` | Geri bildirim modunun (`DINPUT8.dll`) kaynak kodu ve derleme talimatı |
| Yayınlar (Releases) | Üç zip: yalnız altyazı / dublaj ve altyazı / dublaj, altyazı ve mod. Oyun dosyaları zip'lerde, depoda değil |

## Kurallar

1. **Önce oku, sonra sor.** Kullanıcının oyun klasöründe ya da ayar dosyalarında bir şeyi DEĞİŞTİRMEDEN önce ne yapacağını
   söyle ve onay al. Değiştireceğin dosyanın yedeğini al. Bilgi toplamak için salt okuma yeterli.
2. **Kişisel bilgi gönderme.** Raporda kullanıcı adı geçen yolları `%USERPROFILE%` / `%APPDATA%` biçiminde yaz. Epic oyunu
   başlatırken komut satırına oturum jetonu koyar (`-AUTH_PASSWORD=…`, `-AUTH_TYPE=…`, `-epicusername=…`, `-epicuserid=…` gibi):
   bunların **değerlerini sil**, yalnız argümanın adını yaz.
3. **Oyun dosyası paylaşma.** Oyunun kendi dosyalarını (exe, `.bsm`, `.fsb`, `.bik`, `.lbf` …) depoya, Issue'ya ya da başka bir
   yere yükleme. Boyut, SHA-256, sürüm numarası, dosya listesi ve kısa metin alıntısı yeterli.
4. **Ölçtüğünü ölçtüğün gibi yaz.** "Çalışmadı" yerine ne denendi, ne görüldü (menü dili, sesin dili, hata mesajı) yaz.
   Tahmini ayrı başlıkta ver.
5. **Rapor yolu:** bulgular → GitHub **Issue** (şablon: "Epic raporu"). Kod ya da `Kur.bat` düzeltmesi → **Pull Request**
   (`gelistirici/` altındaki dosyalar üzerinde; biz kendi derleme düzenimize aktarırız). Kullanıcının GitHub hesabı yoksa
   raporu ona düz metin olarak ver, o bize iletir.

## Kısa teknik özet

- Oyun dilini **Steam'den** alır (Steam API → `int, fra, deu, ita, esp, jpn, chn, cht, kor`). Türkçe yuvası yok; yama
  **İtalyanca** ve **Korece** yuvaların dile özgü dosyalarını Türkçe olanlarla değiştirir.
- **Epic'te** dil, Epic uygulamasının dilinden gelir (ölçüldü: Epic uygulaması Italiano → oyun İtalyanca yuvada açıldı).
  Ayar dosyasındaki `Language=` ve `-epiclocale=it` argümanı işe yaramadı. Ayrıntı ve açık sorular `gelistirici/EPIC.md`'de.
- Kurulum: zip'teki `TR_*` klasörlerindeki `dosyalar\` içeriği oyunun klasörüne kopyalanır (elle ya da `Kur.bat` ile;
  `Kur.bat` asılları `TR_yedek\`e alır, `Kaldir.bat` geri koyar).
