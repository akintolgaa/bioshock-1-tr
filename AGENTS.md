# Yapay zekâ asistanları için talimatlar (AGENTS.md)

> **English summary:** Turkish subtitle + Turkish dub patch for *BioShock Remastered* (Steam: *BioShock: Legacy Edition*,
> app 409710, game v1.0.29852). It hijacks two language slots: **Italian = Turkish dub + subtitles**, **Korean = Turkish
> subtitles, English audio**. Tested by us **only on Steam**. **Epic Games Store** support was added in 0.1.4 from a
> contributor's findings (the game runs from `Build\FinalEpic`; the feedback mod redirects `-epiclocale`) but our build is
> untested on Epic: read `gelistirici/EPIC.md`, try it, collect the listed facts (read-only, redact personal data and
> `-AUTH_*` tokens), and report them as a GitHub **Issue**; send fixes as a **Pull Request**. You have **no push access** to this repository: fork it, push your
> branch to the fork, open the Pull Request from there (exact steps below, "Düzeltme gönderme"). Docs are in Turkish; answer
> the user in their language.

Bu depo BioShock Remastered (Steam'de "BioShock: Legacy Sürümü") için Türkçe altyazı ve Türkçe dublaj yamasının yayın
yeridir. Kullanıcın seni bu depoyu incelemen için getirdiyse, büyük olasılıkla **Epic sürümünde** yamayı denememize ya da bir sorunu
bulmamıza yardım edeceksin. Önce bu dosyayı, sonra `gelistirici/TEKNIK.md` ve `gelistirici/EPIC.md`'yi oku.
**Bir şeyi düzelttiysen** ve `git push` reddedildiyse aşağıdaki "Düzeltme gönderme" bölümünü uygula.

## Depoda ne var

| Yol | Ne |
|---|---|
| `README.md` | Oyuncu için kurulum anlatımı (Steam; Epic bölümü ayrı) |
| `GERI_BILDIRIM_MODU.md` | Geri bildirim modunun oyuncu için resimli anlatımı, gönderilenlerin listesi |
| `gelistirici/TEKNIK.md` | Yamanın nasıl çalıştığı: dil yuvaları, dosya türleri, paket yapısı, ölçülmüş gerçekler |
| `gelistirici/EPIC.md` | Epic sürümü: durum, bilinenler, yamanın Epic'te yaptıkları, açık kalanlar, rapor biçimi |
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
5. **Rapor yolu:** bulgular → GitHub **Issue**. Kod ya da `Kur.bat` düzeltmesi → **Pull Request**
   (`gelistirici/` altındaki dosyalar üzerinde; biz kendi derleme düzenimize aktarırız). İkisinin de adımları aşağıda.
   Kullanıcının GitHub hesabı yoksa raporu ona düz metin olarak ver, o bize iletir.

## Düzeltme gönderme: çatal + Pull Request (adım adım)

Bu depoya doğrudan `git push` yapamazsın; yazma yetkisi yalnız depo sahibinde. `git push` "permission denied" ya da 403
verdiyse hata sende değil, yol bu: değişikliğini **kendi çatalına** (fork) gönderir, oradan **Pull Request** açarsın.
Komutları deponun klonunda çalıştır. `<KULLANICI>` kullanıcının GitHub adıdır.

1. **Değişikliği bir dala al.** Dal adı ne yaptığını söylesin:

   ```
   git switch -c epic-duzeltme
   ```

   Değişikliği `main` üstünde commit'lediysen de aynı komut yeter; commit'ler yeni dalda da durur.

2. **Yalnız kaynak dosyaları commit'le.** Değişiklik `gelistirici/` altında olmalı. Derlenmiş dosya (`.dll`, `.exe`, `.obj`),
   oyun dosyası, günlük ve ayar dosyası ekleme:

   ```
   git status
   git add gelistirici/kurulum/Kur.bat
   git commit -m "Kur.bat: Epic kurulumunu tanı"
   ```

   `git add` satırına kendi değiştirdiğin dosyaları tek tek yaz; `git add -A` kullanma.

3. **Çatal aç, dalı çatala gönder.**

   `gh` kuruluysa ve `gh auth status` giriş gösteriyorsa:

   ```
   gh repo fork --remote --remote-name catal
   git push -u catal epic-duzeltme
   ```

   `gh` yoksa kullanıcı tarayıcıda https://github.com/akintolgaa/bioshock-1-tr sayfasındaki **Fork** düğmesine basar, sonra:

   ```
   git remote add catal https://github.com/<KULLANICI>/bioshock-1-tr.git
   git push -u catal epic-duzeltme
   ```

   Giriş gerekiyorsa (`gh auth login` ya da açılan tarayıcı penceresi) bunu **kullanıcı** yapar. Parola ya da jeton isteme,
   bir dosyaya yazma.

4. **Pull Request aç.**

   `gh` ile (açıklamayı deponun DIŞINDA bir dosyaya yaz):

   ```
   gh pr create --repo akintolgaa/bioshock-1-tr --base main --head <KULLANICI>:epic-duzeltme --title "Epic: Kur.bat Epic kurulumunu tanıyor" --body-file <açıklama dosyası>
   ```

   Tarayıcıda: `git push` çıktısındaki bağlantı ya da çatal sayfasındaki **Compare & pull request** düğmesi.

   Açıklamada şu üç başlık dolu olsun:
   - **Ne değişti ve neden:** sorun neydi, hangi dosyada neyi değiştirdin.
   - **Hangi kurulumda denendi:** Steam / Epic / diğer, oyun sürümü, seçili dil.
   - **Nasıl sınandı:** ne yaptın, ne gördün (menü dili, sesin dili, modun günlüğünden ilgili satırlar).

5. **Sonrası.** Değişikliği okur, kendi derleme düzenimize aktarır, sınar ve sonucu Pull Request'e yazarız. Bir şeyin
   değişmesini istersek aynı dala yeni commit ekle ve `git push` yap; Pull Request kendiliğinden güncellenir. Yayınlardaki
   `DINPUT8.dll` her zaman bizim derlememizdir; senin derlediğin dosya yayına girmez.

## Hata bildirme: Issue (adım adım)

1. **Önce var mı diye bak:** https://github.com/akintolgaa/bioshock-1-tr/issues (kapalılar dahil). Varsa yenisini açma,
   ona yorum yaz.
2. **Yeni Issue aç, şablonu seç:** Epic kurulumuysa "Epic raporu", değilse "Hata bildirimi". `gh` ile:

   ```
   gh issue create --repo akintolgaa/bioshock-1-tr --title "Hata: ..." --body-file <rapor dosyası>
   ```

   Bu yolda şablon kendiliğinden gelmez; başlıklarını `.github/ISSUE_TEMPLATE/` altındaki dosyadan al.
3. **Raporda olması gerekenler:**
   - Yama sürümü ve hangi zip; mağaza (Steam / Epic / diğer); oyun sürümü; seçili dil.
   - Ne yapıldı, ne bekleniyordu, ne görüldü (menü dili, sesin dili, hata mesajı). Tahmin ayrı başlıkta.
   - Mod kuruluysa `Build\Final\TurkceDublaj_GeriBildirim\gunluk.txt`: ilk 40 satır ve sorunun olduğu andaki satırlar.
   - Kurulum sorunuysa `Kur.bat` penceresindeki yazı.
4. **Göndermeden önce temizle** (2. ve 3. kural): kullanıcı adı geçen yollar `%USERPROFILE%` / `%APPDATA%` biçiminde, Epic
   jetonları silinmiş, oyun dosyası eklenmemiş. 0.1.1 ve öncesinin mod günlüğünde `on plan:` geçen satırları sil.
5. **Tek Issue'da tek konu.**

Dublajdaki tek tek bozuk replikler için Issue açma: onları oyundaki geri bildirim modu (Tab, sonra Esc listesinde Gönder)
bize ulaştırır.

## Kısa teknik özet

- Oyun dilini **Steam'den** alır (Steam API → `int, fra, deu, ita, esp, jpn, chn, cht, kor`). Türkçe yuvası yok; yama
  **İtalyanca** ve **Korece** yuvaların dile özgü dosyalarını Türkçe olanlarla değiştirir.
- **Epic'te** oyun `Build\FinalEpic` klasöründen çalışır ve dili komut satırındaki **ilk** `-epiclocale=` değerinden alır;
  onu Epic uygulaması kendi diliyle verir. Geri bildirim modu bu değeri Türkçe yuvaya çevirir; mod yoksa Epic uygulamasının
  dili değiştirilir. Ayar dosyasındaki `Language=` etkisiz. Ayrıntı ve açık kalanlar `gelistirici/EPIC.md`'de.
- Kurulum: zip'teki `TR_*` klasörlerindeki `dosyalar\` içeriği oyunun klasörüne kopyalanır (elle ya da `Kur.bat` ile;
  `Kur.bat` asılları `TR_yedek\`e alır, `Kaldir.bat` geri koyar).
