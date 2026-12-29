// =============================================================================
// turkce_dublaj_mod.cpp — BioShock Remastered Türkçe dublaj GERİ BİLDİRİM MODU (DINPUT8.dll vekili, 32 bit)
// =============================================================================
// Dublajla oynamak için GEREKMEZ (ses paketi yeter); yardım etmek isteyen oyuncu ekler.
//   - Oyun akarken işaret tuşu (varsayılan Tab, ayarlanır): o an çalan ya da az önce biten repliği "sorunlu" işaretler;
//     3 sn içinde aynı tuşa yeniden basmak işareti geri alır.
//   - Oyunun Esc menüsü açıkken sağda son dinlenen replikler: Türkçesini / İngilizcesini çal, [✓|×] durum düğmesi, Gönder.
//     Tab ile fare listeye geçer; Tab / Esc oyunun menüsüne geri verir. Oyunu kendimiz DURDURMAYIZ (menüde zaten durur).
//   - Ayrıntılı panel: duyulan replikler (ve spoiler uyarılı "Bütün replikler"), işaret koy/kaldır, isteğe bağlı sorun
//     etiketi, yanlış okunan kelime, açıklama / çeviri önerisi; alt satırın başında isteğe bağlı ad ("Kullanıcı:").
//   - Türkçe çalmayan replik, konuşmalı video ve harita sesi "dublajı eksik" diye işaretlenir.
//   - Üç kip: dublaj / altyazı / kapalı; oyunun diline göre açılır, Esc menüsündeki anahtarla değişir.
//
// NASIL ÇALIŞIR:
//   1) Oyunun Build\Final klasörüne DINPUT8.dll adıyla EKLENİR (oyunun hiçbir dosyası değişmez; silince iz kalmaz). Oyun onu
//      yükler, biz DirectInput8Create çağrısını sistemdeki gerçek dinput8.dll'e aktarırız.
//   2) Oyunun exe'sindeki içe aktarma tablosunda (IAT: dış DLL fonksiyonlarının adres listesi) birkaç adresi kendi
//      fonksiyonumuzla değiştiririz: FMOD playSound / createStream / createSound / Channel::setPaused (hangi ses çalıyor,
//      menü açık mı), CreateDXGIFactory(1) ve D3D11CreateDevice (ekrana çizebilmek için), birkaç fare/klavye fonksiyonu
//      (pencere açıkken oyun tuş görmesin). Makine koduna yama YOK.
//   3) Kararlar <veri klasörü>\kararlar.tsv'ye EKLENİR; ayar dosyasında sunucu adresi varsa işaretler oraya gönderilir.
// DINPUT8.dll'in yanında TurkceDublaj_GeriBildirim.ini yoksa DLL yalnız vekillik yapar, başka hiçbir şey yapmaz.
// Üçüncü taraf: Dear ImGui 1.91.9b (MIT) — pencere çizimi.
// =============================================================================
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <cstdio>
#include <cmath>
#include <cctype>
#include <cstdint>
#include <cstdarg>
#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <deque>
#include <set>
#include <algorithm>
#include <winhttp.h>
#include <bcrypt.h>
#include "imgui.h"
#include "imgui_impl_dx11.h"

static const wchar_t* INI_ADI = L"TurkceDublaj_GeriBildirim.ini";
static const char* MOD_SURUM = "0.12";               // raporla gider (hangi mod sürümü gönderdi)
static const char* OYUN = "bs1";                    // raporla gider (sunucu oyunları ayırır; BS2 derlemesinde değişecek)
static const char* STEAM_NO = "409710";             // oyunun Steam numarası: dil appmanifest_<no>.acf'den okunur (BS2 derlemesinde değişecek)

// ── 0) ORTAK DURUM ───────────────────────────────────────────────────────────────────────────────────────────
static HMODULE       g_ben;                         // bizim DLL
static std::wstring  g_veri;                        // veri klasörü (sonda \); boşsa mod kapalı
static bool          g_sina = false;                // sınama programı (sina.exe) altında mı: ses çalınmaz, yalnız günlüğe yazılır
static volatile LONG g_acik = 0;                    // pencere açık mı
// MENÜDE FARE BİZDE: oyun menü imlecini Windows imlecinden değil farenin ham hareketinden kendisi hesaplıyor (ölçüldü:
// aralarında yüzlerce piksel fark, oran tutarsız) → oyunun imleciyle bizim satırlara tıklanamaz, taklidi de her
// oyuncunun ayarında tutmaz. Çözüm ayrıntılı panelin düzeneği: Esc menüsünde Tab → fare/klavye bize geçer (oyun boş
// giriş görür, imleci donar), imleci biz çizeriz; Tab / Esc → oyunun menüsüne geri verilir.
static volatile LONG g_menu_fare = 0, g_menu_fare_birak = 0;
#define BIZDE (g_acik || g_menu_fare)               // giriş bizde mi (panel ya da menü katmanı)
static HWND          g_pencere;                     // oyun penceresi
// 32 bit süreçte 64 bitlik değer tek işlemde okunup yazılmaz (yırtılır) → yalnız bu ikisiyle
static inline void an_yaz(volatile LONGLONG* x, ULONGLONG v) { InterlockedExchange64(x, (LONGLONG)v); }
static inline ULONGLONG an_oku(volatile LONGLONG* x) { return (ULONGLONG)InterlockedCompareExchange64(x, 0, 0); }
// "t, su'dan en çok ms önce mi": t başka iş parçacığında su'dan SONRA yazılmış olabilir
static inline bool taze(ULONGLONG t, ULONGLONG su, ULONGLONG ms) { return t && (t >= su || su - t < ms); }
static volatile LONGLONG g_tus_an = 0;               // son Esc / Start basılma anı (menü tespiti; an_yaz / an_oku)

static std::wstring genis(const std::string& s) {   // UTF-8 → UTF-16
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring o(n, 0); if (n) MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &o[0], n);
    return o;
}

// Günlük: <veri>\gunluk.txt. Oyunun iş parçacıklarını bekletmemek için satırlar kuyruğa girer, yazıcı iş parçacığı yazar.
static SRWLOCK g_gk = SRWLOCK_INIT;
static std::string g_gunluk_kuyruk;
static void damga(char* b) {
    SYSTEMTIME t; GetLocalTime(&t);
    sprintf(b, "%04d-%02d-%02d %02d:%02d:%02d.%03d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
}
static void gunluk(const char* bicim, ...) {
    char g[1200], d[40]; va_list a;
    va_start(a, bicim); _vsnprintf(g, sizeof g - 1, bicim, a); va_end(a); g[sizeof g - 1] = 0;
    damga(d);
    AcquireSRWLockExclusive(&g_gk);
    if (g_gunluk_kuyruk.size() < 1 << 20) { g_gunluk_kuyruk += d; g_gunluk_kuyruk += "  "; g_gunluk_kuyruk += g; g_gunluk_kuyruk += "\r\n"; }
    ReleaseSRWLockExclusive(&g_gk);
}
static bool ekle(const wchar_t* ad, const std::string& s) {   // dosyanın sonuna ekle (yoksa yarat)
    HANDLE h = CreateFileW((g_veri + ad).c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD y = 0; BOOL ok = WriteFile(h, s.data(), (DWORD)s.size(), &y, nullptr);
    CloseHandle(h); return ok && y == s.size();
}
static void kuyrugu_yaz(bool bekleme = true) {      // bekleme=false: süreç kapanırken kilit sahibi ölmüş olabilir → takılma
    std::string a;
    if (bekleme) AcquireSRWLockExclusive(&g_gk); else if (!TryAcquireSRWLockExclusive(&g_gk)) return;
    a.swap(g_gunluk_kuyruk); ReleaseSRWLockExclusive(&g_gk);
    if (!a.empty()) ekle(L"gunluk.txt", a);
}

// ── 1) VERİ: satır listesi + kararlar ───────────────────────────────────────────────────────────────────
struct Surum { int no = 0; std::string dosya, puan, tohum, engel, metin; bool uygun = false, secili = false; float sure = 0; };
struct Satir {
    std::string ses, konusan, en_wav, tr, en; int kurulu = 0;        // kurulu: şu an oyundaki Türkçe sürüm (0 = yok)
    bool video = false;                             // 0.7: oynatılan konuşmalı VİDEO (Türkçesi paketteyse listede hazır, değilse oyun açınca eklenir)
    bool dokum = false;                             // 0.10: metin yalnız sesin dökümü; oyunda bu sesin ALTYAZISI YOK (S satırının 8. alanı 1)
    std::vector<Surum> surumler;
};
struct Rapor {                                      // bir sürüm için oyuncunun hükmü (puan alanı eski kayıtlar okunsun diye durur, kullanılmaz)
    bool onay = false, yeniden = false, yeniden_oto = false, isaret = false, calindi = false;   // calindi: çaldı, sorun bildirilmedi diye YAZILDI (Gönder)
    bool eksik = false;                             // EKSİK DUBLAJ (0.7): replik Türkçe çalmıyor, oyuncu "dublajı yapılsın" dedi (hep sürüm 0)
    int puan = 0; std::set<std::string> etiket, kelime; std::string notu;
    bool sorunlu() const { return isaret || !etiket.empty() || !kelime.empty(); }
};
static SRWLOCK g_vk = SRWLOCK_INIT;                 // g_satir / g_dizin / g_harita_ozet kilidi (kararlar yalnız çizim iş parçacığında)
struct HaritaOzet { std::string ses; int tr = 0; };
struct OzetAnahtar { uint32_t boy; uint64_t h; bool operator==(const OzetAnahtar& o) const { return boy == o.boy && h == o.h; } };
struct OzetKarma { size_t operator()(const OzetAnahtar& k) const { uint64_t x = k.h ^ ((uint64_t)k.boy * 0x9e3779b97f4a7c15ULL); return (size_t)(x ^ (x >> 32)); } };
static std::vector<Satir> g_satir;
static std::unordered_map<std::string, int> g_dizin; // küçük harfli ses adı → g_satir sırası
static std::set<std::string> g_sozsuz;               // içinde SÖZ olmayan sesler (çığlık, öksürük, boğulma; küçük harfli ad): işaret tuşu atlar
static std::unordered_map<OzetAnahtar, HaritaOzet, OzetKarma> g_harita_ozet;   // (boy, fnv64_ornek) → haritaya gömülü ses adı
static std::map<std::string, int> g_sec;            // ses → seçilen sürüm (kararlar)
static std::map<std::string, Rapor> g_rapor;        // "ses|sürüm" → son rapor
static FILETIME g_liste_zaman{};
static volatile LONG g_liste_hazir = 0;
static SRWLOCK g_vdk = SRWLOCK_INIT; static std::vector<Satir> g_video_satir, g_video_bekleyen;   // 0.7 video satırları (VİDEO SATIRI)

static std::string kucuk(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }
static std::vector<std::string> bol(const std::string& s, char a) {
    std::vector<std::string> o; size_t b = 0;
    for (;;) {
        size_t k = s.find(a, b);
        o.push_back(s.substr(b, k == std::string::npos ? k : k - b));
        if (k == std::string::npos) return o;
        b = k + 1;
    }
}
static void satir_sonu(std::string& l) { if (!l.empty() && l.back() == '\r') l.pop_back(); }
static bool oku(const std::wstring& yol, std::string& ic, FILETIME* z = nullptr) {
    HANDLE h = CreateFileW(yol.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD n = GetFileSize(h, nullptr), y = 0; if (n == INVALID_FILE_SIZE || n > (256u << 20)) n = 0;   // hata / dev dosya: boş say (bad_alloc çöküşü)
    ic.resize(n); if (n) ReadFile(h, &ic[0], n, &y, nullptr);
    if (z) GetFileTime(h, nullptr, nullptr, z);
    CloseHandle(h);
    if (ic.size() >= 3 && !memcmp(ic.data(), "\xEF\xBB\xBF", 3)) ic.erase(0, 3);
    return y == n;
}
// satirlar.tsv: S⇥ses⇥konuşan⇥kurulu⇥en_wav⇥tr⇥en[⇥1 = oyunda altyazısı yok, metin döküm]   ve ardından o sesin sürümleri
//               V⇥sürüm⇥dosya⇥puan⇥tohum⇥uygun⇥engel⇥seçili⇥süre⇥okunan metin
//               H⇥boy⇥fnv64_hex⇥ses_adi⇥tr
static void liste_oku() {
    std::string ic; FILETIME z{};
    if (!oku(g_veri + L"satirlar.tsv", ic, &z)) { gunluk("satirlar.tsv okunamadi (hata %lu)", GetLastError()); return; }
    std::vector<Satir> s; std::unordered_map<std::string, int> d; std::set<std::string> sz;
    std::unordered_map<OzetAnahtar, HaritaOzet, OzetKarma> ho;
    for (std::string& l : bol(ic, '\n')) {
        satir_sonu(l);
        auto p = bol(l, '\t');
        if (p[0] == "S" && p.size() >= 7) {
            Satir x; x.ses = p[1]; x.konusan = p[2]; x.kurulu = atoi(p[3].c_str()); x.en_wav = p[4]; x.tr = p[5]; x.en = p[6];
            x.dokum = p.size() > 7 && p[7] == "1"; x.video = !_strnicmp(x.ses.c_str(), "video_", 6);
            d[kucuk(x.ses)] = (int)s.size(); s.push_back(x);
        } else if (p[0] == "V" && p.size() >= 10 && !s.empty()) {
            Surum v; v.no = atoi(p[1].c_str()); v.dosya = p[2]; v.puan = p[3]; v.tohum = p[4]; v.uygun = p[5] == "1"; v.engel = p[6];
            v.secili = p[7] == "1"; v.sure = (float)atof(p[8].c_str()); v.metin = p[9]; s.back().surumler.push_back(v);
        } else if (p[0] == "N" && p.size() >= 2) { sz.insert(kucuk(p[1]));
        } else if (p[0] == "H" && p.size() >= 5) {
            uint32_t boy = (uint32_t)strtoul(p[1].c_str(), nullptr, 10);
            uint64_t hh = strtoull(p[2].c_str(), nullptr, 16);
            if (boy && !p[3].empty()) ho[{boy, hh}] = {p[3], atoi(p[4].c_str())};
        }
    }
    size_t n = s.size(), hn = ho.size();
    AcquireSRWLockExclusive(&g_vk);
    // 0.7: oyunda açılmış video satırları liste yenilenince kaybolmasın. g_vk ALTINDA birleşir (kilit sırası g_vk →
    // g_vdk, video_satirlarini_ekle ile aynı): arada eklenen video satırı takasla silinemez
    AcquireSRWLockShared(&g_vdk);
    for (auto& x : g_video_satir) if (!d.count(kucuk(x.ses))) { d[kucuk(x.ses)] = (int)s.size(); s.push_back(x); }
    ReleaseSRWLockShared(&g_vdk);
    g_satir.swap(s); g_dizin.swap(d); g_sozsuz.swap(sz); g_harita_ozet.swap(ho); g_liste_zaman = z; ReleaseSRWLockExclusive(&g_vk);
    gunluk("satir listesi: %u ses, %u harita ozeti", (unsigned)n, (unsigned)hn);
}
static void liste_degistiyse_oku() {                // pencere açılırken: liste dışarıda yenilendiyse (yeni sürüm vb.) tazele
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (GetFileAttributesExW((g_veri + L"satirlar.tsv").c_str(), GetFileExInfoStandard, &a) && CompareFileTime(&a.ftLastWriteTime, &g_liste_zaman)) liste_oku();
}
// kararlar.tsv: zaman⇥ses⇥tür⇥sürüm⇥etiketler(|)⇥kelimeler(|)⇥not⇥puan — yalnız eklenir, SON satır geçerli.
// tür: sec / sec_geri · rapor (etiket+kelime+notun TAM hali) · onay / onay_geri · yeniden_uret / yeniden_uret_geri
//      isaret / isaret_geri (Tab ya da [✓|×] düğmesi) · calindi (oyunda çaldı, sorun bildirilmedi → "Gönder"de yazılır; 0.10 ve öncesinde adı "iyi"ydi)
//      eksik / eksik_geri (0.7: Türkçe çalmayan replikte Tab ya da "Dublajı eksik" düğmesi; sürüm hep 0)
static std::string anahtar(const std::string& ses, int surum) { return kucuk(ses) + "|" + std::to_string(surum); }
static void karar_uygula(const std::vector<std::string>& p) {
    if (p.size() < 4) return;
    const std::string &ses = p[1], &tur = p[2]; int v = atoi(p[3].c_str());
    if (tur == "sec") { g_sec[kucuk(ses)] = v; return; }
    if (tur == "sec_geri") { g_sec.erase(kucuk(ses)); return; }
    Rapor& r = g_rapor[anahtar(ses, v)];
    if (tur == "onay" || tur == "onay_geri") { r.onay = tur == "onay"; return; }
    if (tur == "yeniden_uret" || tur == "yeniden_uret_geri") { r.yeniden = tur == "yeniden_uret"; r.yeniden_oto = r.yeniden && p.size() > 4 && p[4] == "otomatik"; return; }
    if (tur == "isaret" || tur == "isaret_geri") { r.isaret = tur == "isaret"; r.calindi = false; if (!r.isaret) { r.etiket.clear(); r.kelime.clear(); } return; }   // işaret kalkınca etiket / kelime de (0.10'da kalıyordu). calindi, geri alınca da: sunucuda son kayıt artık o değil, Gönder yeniden yazabilsin
    if (tur == "calindi" || tur == "iyi") { r.calindi = true; return; }   // "iyi": 0.10 ve öncesinin aynı kaydı
    if (tur == "eksik" || tur == "eksik_geri") { r.eksik = tur == "eksik"; return; }
    if (tur == "rapor") {
        r.etiket.clear(); r.kelime.clear(); r.notu.clear(); r.puan = 0;
        if (p.size() > 4) for (auto& e : bol(p[4], '|')) if (!e.empty()) r.etiket.insert(e);
        if (p.size() > 5) for (auto& e : bol(p[5], '|')) if (!e.empty()) r.kelime.insert(e);
        if (p.size() > 6) r.notu = p[6];
        if (p.size() > 7) r.puan = std::max(0, std::min(5, atoi(p[7].c_str())));
        if (r.sorunlu()) r.calindi = false;        // "calindi"den sonra etiketlenen (0.10 ve öncesi): × kalkınca yeniden yazılabilsin
    }
}
static void kararlar_oku() {
    std::string ic; if (!oku(g_veri + L"kararlar.tsv", ic)) return;
    int n = 0;
    for (std::string& l : bol(ic, '\n')) { satir_sonu(l); auto p = bol(l, '\t'); if (p.size() >= 4) { karar_uygula(p); n++; } }
    gunluk("onceki kararlar: %d", n);
}
// Paketteki (kurulu) sürümden farklıysa modül sesi o an kendi WAV'ından verir → toplu FSB kurulumu beklenmez, seçim bir
// sonraki çalışta duyulur.
struct Canli { int no; std::string dosya; unsigned ms; };
static SRWLOCK g_cnk = SRWLOCK_INIT; static std::unordered_map<std::string, Canli> g_canli;
static int etkin_surum(const Satir& s) {
    auto i = g_sec.find(kucuk(s.ses)); if (i != g_sec.end()) return i->second;
    for (auto& v : s.surumler) if (v.secili) return v.no;
    return 0;
}
static const Surum* surum_bul(const Satir& s, int no) { for (auto& v : s.surumler) if (v.no == no) return &v; return nullptr; }
// OYUNDA DUYULAN SÜRÜM: kurulu paketteki sürüm
static int oyundaki(const Satir& s) {
    auto i = g_sec.find(kucuk(s.ses)); if (i == g_sec.end()) return s.kurulu;
    auto v = surum_bul(s, i->second); return v && !v->dosya.empty() ? i->second : s.kurulu;
}
static void canli_guncelle() {                      // çağıran g_satir'ı okuyabilir durumda olmalı (g_vk ya da tek iş parçacığı)
    std::unordered_map<std::string, Canli> y;
    for (auto& s : g_satir) { int e = oyundaki(s); if (!e || e == s.kurulu) continue; auto v = surum_bul(s, e); if (v && !v->dosya.empty()) y[kucuk(s.ses)] = {e, v->dosya, (unsigned)(v->sure * 1000)}; }
    size_t n = y.size(); AcquireSRWLockExclusive(&g_cnk); g_canli.swap(y); ReleaseSRWLockExclusive(&g_cnk);
    static size_t onceki = (size_t)-1; if (n != onceki) { onceki = n; gunluk("canli verilecek ses: %u", (unsigned)n); }
}
static std::string g_durum;                         // pencerenin altındaki durum satırı
static bool karar_yaz(const std::string& ses, const char* tur, int surum, const std::string& et = "", const std::string& ke = "", std::string notu = "", int puan = 0) {
    for (char& c : notu) if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    char d[40]; damga(d); d[19] = 0;
    std::string s = std::string(d) + "\t" + ses + "\t" + tur + "\t" + std::to_string(surum) + "\t" + et + "\t" + ke + "\t" + notu + "\t" + std::to_string(puan);
    if (!ekle(L"kararlar.tsv", s + "\n")) { g_durum = "KAYDEDİLEMEDİ: kararlar.tsv yazılamıyor"; gunluk("HATA karar yazilamadi"); return false; }
    karar_uygula(bol(s, '\t')); if (!strncmp(tur, "sec", 3)) canli_guncelle(); return true;
}

// ── 2) ÇALAN SESLER (FMOD) ────────────────────────────────────────────────────────────────────────────────────
// FMOD Ex'in C++ üye fonksiyonları __stdcall'dur (bezeli adda "QAG"): ilk parametre nesnenin kendisi → düz C gibi kancalanır.
typedef int (__stdcall *FnPlay)(void* sistem, int kanal, void* ses, bool bekle, void** cikis);
typedef int (__stdcall *FnAd)(void* ses, char* ad, int boy);
typedef int (__stdcall *FnUst)(void* ses, void** ust);
typedef int (__stdcall *FnBoy)(void* ses, unsigned* boy, unsigned birim);
static void* g_sistem = nullptr;                    // oyunun FMOD sistemi (ilk playSound'dan)
static FnPlay a_play; static FnAd f_ad; static FnUst f_ust; static FnBoy f_boy;
struct Calan {
    std::string ses;
    ULONGLONG an = 0;
    int kez = 1;
    unsigned ms = 0;
    int tr = 1;                 // tr: Türkçe bankadan mı çaldı (0 = başka dilin bankası)
    void* kanal = nullptr;      // FMOD Channel* tutamacı (video için nullptr)
    ULONGLONG dur_bas = 0;      // kanal (ya da video) şu an duraklatıldıysa başlangıç anı (0 = akıyor)
    ULONGLONG dur_toplam = 0;   // bu çalmada biriken toplam duraklatma süresi (ms)
    void* video = nullptr;      // açık videonun Bink tutamacı (BinkClose gelince bitti yazılır)
    ULONGLONG canli = 0;        // kanalın çaldığı son görülen an (her yeni ses başlarken ve 500 ms'de bir bakılır)
    ULONGLONG sustu = 0;        // kanalın çalmadığı ilk görülen an (yarım saniyelik yoklama yazar; kaydı kapatmaz)
    ULONGLONG bitti = 0;        // bitiş anı (0 = bilinmiyor): oyunun ERKEN KESTİĞİ ses boyu kadar çalıyor sayılmasın
    bool cok = false;           // önceki bir çalışında (aynı dilde) yarısından çoğu çaldı: aynı ses yeniden çalınca kayıt yenilenir, bu taşınır
    ULONGLONG bitis() const { ULONGLONG b = an + ms + dur_toplam; return bitti && bitti < b ? bitti : b; }
    // Yarısından çoğu çaldı mı: "calindi" kaydı buna bakar (başlar başlamaz kesilen söz için "sorun bildirilmedi" demenin anlamı yok).
    // Duraklatılan süre sayılmaz; boyu bilinmeyen ses çalmış sayılır.
    bool cogu_caldi(ULONGLONG su) const {
        if (cok || !ms) return true;
        ULONGLONG son = bitis(), bas = an + dur_toplam;
        if (!bitti) {                               // sürüyor, duraklatılmış ya da sustuğu görülmüş ama kapanmamış (kapat() ile aynı karar)
            if (dur_bas) { if (dur_bas < son) son = dur_bas; }      // duraklatıldığı an kesin bilinir
            else if (sustu && sustu + 350 < son) son = canli > an ? canli : an;
            if (su < son) son = su;
        }
        return son > bas && (son - bas) * 2 >= ms;
    }
    // Kanal artık çalmıyor. Boyu dolmadan kesildiyse ve kesilme anı bilinmiyorsa (simdi = false) bitiş, çaldığı SON GÖRÜLEN andır:
    // geç fark edilen kesilme "şimdi bitti" sayılırsa kayıt, ondan sonra biten sözün yerine geçer.
    // "Boyu doldu mu" sorusu da kapatıldığı ana değil, sustuğu ilk görülen ana (sustu) sorulur.
    void kapat(ULONGLONG su, bool simdi) {
        if (!simdi && sustu && sustu < su) su = sustu;
        bool durmus = dur_bas != 0;                 // duraklatılmışken kapandı (menüden kayıt yükleme): çalınan süre kesin, bitiş son görüldüğü an
        if (durmus) { if (!simdi) su = std::min(su, std::max(canli, dur_bas)); if (su > dur_bas) dur_toplam += su - dur_bas; dur_bas = 0; }
        kanal = nullptr; if (bitti) return;
        // 350 ms pay: "an" çalma çağrısından sonra alınır, saat 15 ms adımlı, FMOD'un söylediği boy da biraz uzun olabilir → doğal bitiş
        bitti = simdi || durmus || su + 350 >= an + ms + dur_toplam ? su : canli > an ? canli : an; if (!bitti) bitti = 1;
    }
};
static SRWLOCK g_ck = SRWLOCK_INIT;
static std::deque<Calan> g_calan;                   // en yeni başta; aynı ses tekrar çalınca başa taşınır
static std::set<std::string> g_diger;               // listede olmayan sesler: her biri günlüğe bir kez (yol doğrulaması)
static volatile LONG g_play_say = 0;
  // oyunun son açtığı harita dosyası (7b; tespitler de kullanır)

static SRWLOCK g_bk = SRWLOCK_INIT;   // bellekten açılan ses → uzunluk (ms)
static std::unordered_map<void*, OzetAnahtar> g_bellek_ozet;   // bellekten açılan ses → (boy, fnv64_ornek)
static volatile LONG g_bellek_say = 0, g_harita_taninan_say = 0;
static uint64_t fnv64_ornek(const uint8_t* b, size_t n) {
    uint64_t h = 0xcbf29ce484222325ULL;
    auto adim = [&](const uint8_t* p, size_t k) { for (size_t i = 0; i < k; i++) h = (h ^ p[i]) * 0x100000001b3ULL; };
    if (n <= 768) { adim(b, n); return h; }
    adim(b, 256); adim(b + (n - 256) / 2, 256); adim(b + (n - 256), 256); return h;
}
static bool bellek_ozet_hesapla(const char* ad, unsigned kip, void* ek, OzetAnahtar* cikis) {
    if (!(kip & 0x10000800) || !ad || !ek) return false;
    const unsigned* e = (const unsigned*)ek;
    if (e[0] < 8) return false;
    unsigned boy = e[1];
    if (!boy || boy > (64u << 20)) return false;
    cikis->boy = boy;
    cikis->h = fnv64_ornek((const uint8_t*)ad, boy);
    return true;
}
static void bellek_ozet_kaydet(void* ses, const OzetAnahtar* oz) {
    if (!ses) return;
    AcquireSRWLockExclusive(&g_bk);
    if (!oz) g_bellek_ozet.erase(ses);
    else { if (g_bellek_ozet.size() > 20000) g_bellek_ozet.clear(); g_bellek_ozet[ses] = *oz; }
    ReleaseSRWLockExclusive(&g_bk);
}
static bool bellek_ad_bul(void* ses, std::string& ad_cikis, int* tr_cikis = nullptr) {
    OzetAnahtar oz{}; bool var = false;
    AcquireSRWLockShared(&g_bk);
    auto i = g_bellek_ozet.find(ses);
    if (i != g_bellek_ozet.end()) { oz = i->second; var = true; }
    ReleaseSRWLockShared(&g_bk);
    if (!var) return false;
    AcquireSRWLockShared(&g_vk);
    auto j = g_harita_ozet.find(oz);
    bool ok = j != g_harita_ozet.end();
    if (ok) { ad_cikis = j->second.ses; if (tr_cikis) *tr_cikis = j->second.tr; }
    ReleaseSRWLockShared(&g_vk);
    return ok;
}
static Calan son_calan() {                           // en yeni GERÇEK ses: '#' tespit satırları (harita sesi/video/kesildi) atlanır.
    AcquireSRWLockShared(&g_ck); Calan c{"", 0, 0, 0};
    for (auto& x : g_calan) if (x.ses.empty() || x.ses[0] != '#') { c = x; break; }
    ReleaseSRWLockShared(&g_ck); return c;
}

// SES BANKASININ DİLİ. Oyun her konuşmayı createStream ile bankasından açar. Türkçe dublaj yalnız İtalyanca bankalarda
// (.ita_fsb); oyun başka dilde açıldıysa (Korece yuva = Türkçe altyazı + İngilizce ses) konuşma düz .fsb'den gelir →
// Türkçe DEĞİL.
static SRWLOCK g_bdk = SRWLOCK_INIT; static std::unordered_map<void*, char> g_banka_dili;      // akış sesi → 1 Türkçe banka, 0 başka
static void banka_kaydet(void* ses, const char* ad, unsigned kip) {
    if (!ses) return;                               // ad yok / bellekten açılış / geniş karakterli yol: dil bilinmez → aynı adreste kalmış eski kayıt SİLİNİR
    if (kip & 0x11000800) ad = nullptr;
    size_t n = ad ? strlen(ad) : 0; int dil = -1;
    if (n >= 8 && !_stricmp(ad + n - 8, ".ita_fsb")) dil = 1; else if (n >= 4 && !_stricmp(ad + n - 4, ".fsb")) dil = 0;
    AcquireSRWLockExclusive(&g_bdk);
    if (dil < 0) g_banka_dili.erase(ses); else { if (g_banka_dili.size() > 4000) g_banka_dili.clear(); g_banka_dili[ses] = (char)dil; }
    ReleaseSRWLockExclusive(&g_bdk);
}
static int banka_turkce(void* ses) {                 // bilinmiyorsa 1 (eski davranış: Türkçe say)
    AcquireSRWLockShared(&g_bdk); auto i = g_banka_dili.find(ses); int t = i == g_banka_dili.end() ? 1 : i->second; ReleaseSRWLockShared(&g_bdk); return t;
}

// Türkçe yama iki dil yuvasını kullanır; oyunun dili Steam kaydından okunur (kip_belirle, aşağıda 8): DUBLAJ  (italian
// = Türkçe ses + Türkçe altyazı): ses ve metin değerlendirilir, kayıt oyunda çalan ses sürümüyle (1+). ALTYAZI (koreana
// = Türkçe altyazı + İngilizce ses): değerlendirilen ALTYAZI METNİ; kayıtlar SÜRÜM 0 ile yazılır (sunucuda "ses sürümü
// yok, metin değerlendirmesi"). Tab altyazıyı işaretler, listede ▶ / "ses n/m" yok, panelde tek "Altyazı" kartı. KAPALI
// (başka dil: yama yok): mod görünmez, kaydetmez, göndermez. Kancalar yine kurulur; Esc menüsünde tek soluk satır +
// anahtar. BILINMIYOR (dil okunamadı: Steam dışı kurulum): anahtar Dublaj'ı gösterir ama oyuncu dokunana kadar SATIR
// SATIR karar: konuşma Türkçe bankadan (.ita_fsb) çaldıysa dublaj, düz .fsb'den çaldıysa altyazı gibi (Calan.tr).
// TESPİT YALNIZ BAŞLANGIÇ KONUMU: oyuncu anahtarla değiştirir (6d kip_anahtari). Seçim o anki dille birlikte
// <veri>\kip.txt'ye yazılır: "altyazi⇥koreana". Açılışta dosyadaki dil şimdiki dille aynıysa dosyadaki kip geçerli;
// farklıysa (oyuncu Steam dilini değiştirmiş) dosya yok sayılır, tespit geçerli.
enum { KIP_DUBLAJ, KIP_ALTYAZI, KIP_KAPALI, KIP_BILINMIYOR };
static const char* KIP_ADI[] = {"dublaj", "altyazi", "kapali", "bilinmiyor"};      // günlük + kip.txt
static volatile LONG g_kip = KIP_DUBLAJ;             // kur() belirler; sonra yalnız çizim iş parçacığı değiştirir (yardımcı iş parçacığı okur)
static std::string g_dil;                            // Steam kaydındaki oyun dili ("italian", "koreana", …); boş = okunamadı
static bool altyazi_kipi(int tr) { return g_kip == KIP_ALTYAZI || (g_kip == KIP_BILINMIYOR && !tr); }   // tr'li çalış altyazı olarak mı değerlendirilir
static bool gorunum_altyazi() {                      // başlık / açılış yazısı hangi kipin: BILINMIYOR'da en son duyulan repliğe göre
    return g_kip == KIP_ALTYAZI || (g_kip == KIP_BILINMIYOR && !son_calan().tr);
}
static bool satir_altyazi(const Satir& s) {          // elde yalnız replik varsa (panel): BILINMIYOR'da son çalışına bakılır; hiç çalmadıysa dublaj
    if (g_kip != KIP_BILINMIYOR) return g_kip == KIP_ALTYAZI;
    int tr = 1; AcquireSRWLockShared(&g_ck);
    for (auto& x : g_calan) if (!_stricmp(x.ses.c_str(), s.ses.c_str())) { tr = x.tr; break; }
    ReleaseSRWLockShared(&g_ck); return !tr;
}
// EKSİK DUBLAJ (0.7) yardımcıları. ALTYAZISIZ: listede metni olmayan konuşma (paket, bankadaki altyazısız vo_ seslerini de metinsiz
// satır olarak yazar). DUBLAJ YOK: dublaj değerlendirmesinde oyunda Türkçe sürüm yok → ses değerlendirilemez ama "eksik" bildirilir,
// altyazısı sürüm 0 kaydıyla değerlendirilir. Çağıran g_satir'ı okuyabilir durumda olmalı.
static bool altyazisiz(const Satir& s) { return !s.video && s.tr.empty() && s.en.empty(); }
static bool altyazi_yok(const Satir& s) { return s.video || s.dokum || altyazisiz(s); }   // oyunda altyazısı olmayan ses (metni bilinse de)
static int son_tr(const Satir& s) {                  // bu replik en son Türkçe bankadan mı çaldı (hiç çalmadıysa 1)
    int tr = 1; AcquireSRWLockShared(&g_ck);
    for (auto& x : g_calan) if (!_stricmp(x.ses.c_str(), s.ses.c_str())) { tr = x.tr; break; }
    ReleaseSRWLockShared(&g_ck); return tr;
}
// TEK ÖLÇÜT: dublaj değerlendirmesinde ya Türkçe sürüm kurulu değil ya da en son Türkçe bankadan çalmadı.
static bool dublaj_yok(const Satir& s) { return !satir_altyazi(s) && (!oyundaki(s) || !son_tr(s)); }
// EKSİK SATIRI: Türkçesi yok sayılmayacak satır. Video ve altyazısız konuşma HER kipte; öbürleri dublaj kipinde Türkçe
// çalmıyorsa. METİNSİZ EKSİK: tr = o çalış Türkçe miydi. Metni olmasa da Türkçesi kurulu olan ve Türkçe çalan ses eksik
// DEĞİLDİR (Tab, Esc listesi, panel ortak). HÜKÜMSÜZ: altyazı değerlendirmesinde, Türkçesi kurulu ama oyunda altyazısı
// olmayan ses. Ne "altyazı çalındı / sorunlu" (altyazısı yok) ne de "dublajı eksik" (Türkçesi var) denebilir: Tab
// atlar, Esc listesine girmez, panelde yalnız açıklama yazılır.
static bool hukumsuz(const Satir& s, int tr) { return altyazi_kipi(tr) && altyazi_yok(s) && oyundaki(s); }
static bool metinsiz_eksik(const Satir& s, int tr) { return altyazi_yok(s) && !(tr && oyundaki(s)) && !hukumsuz(s, tr); }
static bool eksik_satiri(const Satir& s) { return metinsiz_eksik(s, son_tr(s)) || dublaj_yok(s); }
static bool eksik_mi(const std::string& ses) { auto q = g_rapor.find(anahtar(ses, 0)); return q != g_rapor.end() && q->second.eksik; }
static bool ad_bos(const char* ad) { return !ad || !ad[0] || !strcmp(ad, "(null)"); }
static void kanal_ayir(void* ch, ULONGLONG an = 0, bool simdi = false) {   // an: yalnız bu anda başlayan çalış (0 = hepsi; aynı tutamaç başka iş parçacığında yeni sese verilmiş olabilir); simdi: tam şu an durduruluyor
    if (!ch) return;
    ULONGLONG su = GetTickCount64();
    AcquireSRWLockExclusive(&g_ck);
    for (auto& x : g_calan) if (x.kanal == ch && (!an || x.an == an)) x.kapat(su, simdi);
    ReleaseSRWLockExclusive(&g_ck);
}
static void kanal_dur_guncelle(void* ch, bool dur, bool video = false) {   // video: ch = videonun Bink tutamacı
    if (!ch) return;
    ULONGLONG su = GetTickCount64();
    AcquireSRWLockExclusive(&g_ck);
    for (auto& x : g_calan) if ((video ? x.video : x.kanal) == ch) {
        if (dur) { if (!x.dur_bas) x.dur_bas = su; }
        else if (x.dur_bas) { if (su > x.dur_bas) x.dur_toplam += su - x.dur_bas; x.dur_bas = 0; }
        break;
    }
    ReleaseSRWLockExclusive(&g_ck);
}
static void calan_kaydet(void* ses, void* boy_ses, int sonuc, int canli, void* kanal, bool bekle) {
    char ad[256] = "", ust_ad[256] = ""; void* ust = nullptr; unsigned ms = 0;
    if (!f_ad || f_ad(ses, ad, sizeof ad)) ad[0] = 0;
    ad[255] = 0;
    int harita_tr = -1;
    if (ad_bos(ad)) {
        ad[0] = 0;
        std::string had;
        if (bellek_ad_bul(ses, had, &harita_tr)) {
            _snprintf(ad, sizeof ad - 1, "%s", had.c_str()); ad[255] = 0;
            if (InterlockedIncrement(&g_harita_taninan_say) <= 80) gunluk("harita sesi tanindi: %s (tr %d)", ad, harita_tr);
        }
    }
    if (!ad[0]) return;
    AcquireSRWLockShared(&g_vk); bool bizde = g_dizin.count(kucuk(ad)) != 0; ReleaseSRWLockShared(&g_vk);
    if (!bizde && _strnicmp(ad, "vo_", 3)) {        // efekt/müzik: pencereye girmez, adı bir kez günlüğe
        AcquireSRWLockExclusive(&g_ck); bool yeni = g_diger.size() < 400 && g_diger.insert(ad).second; ReleaseSRWLockExclusive(&g_ck);
        if (yeni) gunluk("baska ses: %s", ad);
        return;
    }
    if (f_ust && !f_ust(ses, &ust) && ust) f_ad(ust, ust_ad, sizeof ust_ad);
    int tr = harita_tr >= 0 ? harita_tr : banka_turkce(ust ? ust : ses);   // konuşmanın açıldığı banka / harita Türkçe mi
    if (f_boy) f_boy(boy_ses ? boy_ses : ses, &ms, 1 /*FMOD_TIMEUNIT_MS*/);
    AcquireSRWLockExclusive(&g_ck);
    int kez = 1; bool cok = false; ULONGLONG su = GetTickCount64();
    for (auto i = g_calan.begin(); i != g_calan.end(); ++i) if (!_stricmp(i->ses.c_str(), ad)) { kez = i->kez + 1; cok = i->tr == (canli ? 1 : tr) && i->cogu_caldi(su); g_calan.erase(i); break; }
    g_calan.push_front({ad, su, kez, ms, canli ? 1 : tr, kanal, (kanal && bekle) ? su : 0, 0}); g_calan.front().cok = cok; if (g_calan.size() > 200) g_calan.pop_back();
    ReleaseSRWLockExclusive(&g_ck);
}
// FMOD_LOWMEM (0x08000000): oyun sesleri "az bellek" kipinde açıyor; o kipte FMOD ses adlarını ATIYOR, getName "(null)"
// dönüyor. Bayrağı yalnız .fsb AKIŞLARINDAN (createStream: konuşma/müzik) kaldırırız; efektler aynı kalır.
typedef int (__stdcall *FnAc)(void* sistem, const char* ad, unsigned kip, void* ek, void** cikis);
static FnAc a_akis, a_ses; static volatile LONG g_ac_say = 0;
static void ac_gunluk(const char* ne, const char* ad, unsigned kip, int r) {   // ilk 60 açılış günlüğe (ad yalnız dosya adıysa)
    if (InterlockedIncrement(&g_ac_say) > 60) return;
    gunluk("%s: kip 0x%08x sonuc %d ad %s", ne, kip, r, !ad ? "(yok)" : (kip & 0x10000800) ? "(bellekten)" : ad);   // OPENMEMORY | OPENMEMORY_POINT
}
static int __stdcall k_akis(void* s, const char* ad, unsigned kip, void* ek, void** c) {
    OzetAnahtar oz{}; bool oz_ok = false;
    if (kip & 0x10000800) __try { oz_ok = bellek_ozet_hesapla(ad, kip, ek, &oz); } __except (EXCEPTION_EXECUTE_HANDLER) { oz_ok = false; }
    int r = a_akis(s, ad, kip & ~0x08000000u, ek, c);
    __try { ac_gunluk("akis", ad, kip, r); if (!r && c && *c) { banka_kaydet(*c, ad, kip); bellek_ozet_kaydet(*c, oz_ok ? &oz : nullptr); } } __except (EXCEPTION_EXECUTE_HANDLER) {} return r;
}
static int __stdcall k_ses(void* s, const char* ad, unsigned kip, void* ek, void** c) {
    OzetAnahtar oz{}; bool oz_ok = false;
    if (kip & 0x10000800) __try { oz_ok = bellek_ozet_hesapla(ad, kip, ek, &oz); } __except (EXCEPTION_EXECUTE_HANDLER) { oz_ok = false; }
    unsigned k = (kip & 0x80) ? kip & ~0x08000000u : kip;          // 0x80 = FMOD_CREATESTREAM
    int r = a_ses(s, ad, k, ek, c);
    __try { if (kip & 0x80) ac_gunluk("ses(akis)", ad, kip, r); if (!r && c && *c) { bellek_ozet_kaydet(*c, oz_ok ? &oz : nullptr); banka_kaydet(*c, (kip & 0x80) ? ad : nullptr, kip); } } __except (EXCEPTION_EXECUTE_HANDLER) {} return r;
}
typedef int (__stdcall *FnBirak)(void* ses); typedef int (__stdcall *FnKip)(void* ses, unsigned* kip); typedef int (__stdcall *FnCaliyor)(void* kanal, bool* c);
static FnBirak f_birak; static FnKip f_kip; static FnCaliyor f_caliyor;
static bool canli_bul(void* ses, Canli* y) {        // bu FMOD sesinin yerine verilecek Türkçe sürüm var mı
    char ad[256] = ""; if (!f_ad || f_ad(ses, ad, sizeof ad)) ad[0] = 0; ad[255] = 0;
    if (ad_bos(ad)) { std::string had; if (!bellek_ad_bul(ses, had)) return false; _snprintf(ad, sizeof ad - 1, "%s", had.c_str()); ad[255] = 0; }
    AcquireSRWLockShared(&g_cnk); auto i = g_canli.find(kucuk(ad)); bool v = i != g_canli.end(); if (v) *y = i->second; ReleaseSRWLockShared(&g_cnk); return v;
}
static void* canli_ac(void* sistem, void* ses, int* no) {
    Canli y; if (!a_akis || !f_birak || !f_kip || !f_caliyor || !canli_bul(ses, &y)) return nullptr;
    unsigned kip = 0; f_kip(ses, &kip);             // aynı 2B/3B + uzaklık kuralı: telsiz/konum davranışı oyunun asıl sesindeki gibi
    kip = (kip & (0x7 | 0x18 | 0x60 | 0x7C0000 | 0x44000000)); void* yeni = nullptr;
    int r = a_akis(sistem, y.dosya.c_str(), kip, nullptr, &yeni);
    if (r || !yeni) { gunluk("canli ses acilamadi (%d): %s", r, y.dosya.c_str()); return nullptr; }
    *no = y.no; return yeni;
}
static SRWLOCK g_slk = SRWLOCK_INIT; static std::vector<std::pair<void*, void*>> g_saklanan;   // (bizim ses, kanal): kanal bitince bırakılır
static void canli_sakla(void* ses, void* kanal) {
    AcquireSRWLockExclusive(&g_slk);
    for (size_t i = 0; i < g_saklanan.size();) { bool c = false; if (f_caliyor(g_saklanan[i].second, &c) || !c) { f_birak(g_saklanan[i].first); g_saklanan.erase(g_saklanan.begin() + i); } else i++; }
    g_saklanan.push_back({ses, kanal}); ReleaseSRWLockExclusive(&g_slk);
}
// MENÜ İŞARETİ: Esc menüsü açılınca oyun o an çalan BÜTÜN ses kanallarını Channel::setPaused(true) ile duraklatır (7-13
// kanal), menüden çıkınca setPaused(false) ile açar. Oyun her yeni sesi FMOD'un olağan deseniyle çalar (duraklatılmış
// başlat → setPaused(false)); bu yüzden SAYI değil, oyunun kendisinin şu an duraklattığı kanal KÜMESİ tutulur: true
// ekler, false çıkarır, playSound'un döndürdüğü (yeniden kullanılan) kanal çıkarılır. Odak kaybında da oyun aynısını
// yapar → menü kuralında "oyun önde" şartı ayrıca aranır.
typedef int (__stdcall *FnKanalDur)(void* kanal, bool dur);
static FnKanalDur a_kanal_dur; static SRWLOCK g_dk = SRWLOCK_INIT; static std::set<void*> g_duraklatilan; static volatile LONG g_dur_adet = 0;
static void dur_kumesi(void* k, bool d) {
    AcquireSRWLockExclusive(&g_dk); if (d) g_duraklatilan.insert(k); else g_duraklatilan.erase(k); LONG n = (LONG)g_duraklatilan.size(); ReleaseSRWLockExclusive(&g_dk);
    InterlockedExchange(&g_dur_adet, n);
}
static int __stdcall k_kanal_dur(void* k, bool d) {
    int r = a_kanal_dur(k, d);
    if (!r && k) { dur_kumesi(k, d); __try { kanal_dur_guncelle(k, d); } __except (EXCEPTION_EXECUTE_HANDLER) {} }
    return r;
}
static bool kanal_caliyor_mu(void* ch); static void kanallari_yokla(bool kapat);
static void ses_teshis_adimi() {                    // yardımcı iş parçacığı: duraklatılmış kanal sayısı değişince (500 ms'de bir bakar) yaz
    static ULONGLONG t = 0; static LONG son = 0; ULONGLONG su = GetTickCount64(); if (su - t < 500) return; t = su;
    kanallari_yokla(false);                         // yeni ses başlamayan sessiz sahnede de kesilme anı en çok yarım saniye şaşar
    // Oyun duraklatılmış bir kanalı setPaused(false) demeden durdurup bırakırsa (menüden kayıt yükleme / ana menüye
    // dönüş) tutamaç kümede kalır, sayı sıfırlanmaz, menü takılı sanılır. FMOD geçersiz tutamaçta hata döner → ayıkla.
    if (g_dur_adet > 0 && f_caliyor) {
        std::vector<void*> k; AcquireSRWLockShared(&g_dk); k.assign(g_duraklatilan.begin(), g_duraklatilan.end()); ReleaseSRWLockShared(&g_dk);
        for (void* x : k) { bool c = false; if (f_caliyor(x, &c)) dur_kumesi(x, false); }
    }
    LONG n = g_dur_adet; if (n != son) { gunluk("oyunun duraklattigi ses kanali: %ld", n); son = n; }
}
typedef int (__stdcall *FnOyunStop)(void* kanal); static FnOyunStop a_oyun_stop;
struct KanalBilgi { std::string ad; unsigned ms = 0; };

// Oyun sesi Channel::stop ile keserse bitiş anı tam bilinir: kanal kayıttan o anda ayrılır
static int __stdcall k_oyun_stop(void* kanal) { __try { kanal_ayir(kanal, 0, !f_caliyor || kanal_caliyor_mu(kanal)); } __except (EXCEPTION_EXECUTE_HANDLER) {} return a_oyun_stop(kanal); }
// (2) VİDEO: BinkSetSoundTrack(adet, izler) BinkOpen'dan ÖNCE çağrılır (BINKSNDTRACK 0x4000 bayrağıyla açılırsa o izler
// çalar)
typedef void (__stdcall *FnBinkIz)(unsigned adet, unsigned* izler); typedef void* (__stdcall *FnBinkAc)(const char* ad, unsigned bayrak);
typedef void (__stdcall *FnBinkKapa)(void* h); static FnBinkKapa a_bink_kapa; typedef int (__stdcall *FnBinkDur)(void* h, int dur); static FnBinkDur a_bink_dur;
static FnBinkIz a_bink_iz; static FnBinkAc a_bink_ac; static unsigned g_bink_izler[8], g_bink_adet = 0;
static void bink_iz_al(unsigned adet, unsigned* izler) { g_bink_adet = adet < 8 ? adet : 8; for (unsigned i = 0; i < g_bink_adet; i++) g_bink_izler[i] = izler ? izler[i] : 0; }
static void __stdcall k_bink_iz(unsigned adet, unsigned* izler) { __try { bink_iz_al(adet, izler); } __except (EXCEPTION_EXECUTE_HANDLER) {} a_bink_iz(adet, izler); }
// VİDEO SATIRI. Oyun KONUŞMALI bir video açınca (dosyanın başlığında 2+ ses izi = dil izleri; Videonun altyazısı yok
// (oyunun kendisinde de yok). Satır oyun iş parçacığında BEKLEYENE yazılır, çizim iş parçacığı g_satir'a ekler
// (video_satirlarini_ekle); liste yeniden okununca da (liste_oku) korunur.
static void video_satiri(const char* yol, const char* ad, int tr, void* tutamac) {   // tr: oyun İtalyanca (= Türkçe) ses izini mi açtı
    unsigned char b[64] = {}; DWORD y = 0;
    HANDLE h = CreateFileA(yol, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    ReadFile(h, b, sizeof b, &y, nullptr); CloseHandle(h);
    if (y < 44 || (memcmp(b, "BIK", 3) && memcmp(b, "KB2", 3))) return;
    unsigned kare = *(unsigned*)(b + 8), pay = *(unsigned*)(b + 28), payda = *(unsigned*)(b + 32), iz = *(unsigned*)(b + 40);
    if (iz < 2) return;                             // konuşmasız (logo, arka plan, tek dil) video: bildirilecek konuşma yok
    unsigned ms = pay ? (unsigned)((unsigned long long)kare * payda * 1000 / pay) : 0;
    std::string ses = "video_";                     // sunucu ses adı kuralı: harf, rakam, _ (en çok 80)
    for (const char* q = ad; *q && *q != '.' && ses.size() < 80; q++) ses += isalnum((unsigned char)*q) ? *q : '_';
    Satir x; x.ses = ses; x.konusan = "Video"; x.video = true;
    AcquireSRWLockExclusive(&g_vdk); g_video_bekleyen.push_back(x); ReleaseSRWLockExclusive(&g_vdk);
    // Türkçe sesi pakette olan videonun satırı listede hazırdır (kurulu > 0): o ize bakılınca Tab "sorunlu" yazar. Türkçesi yoksa ya da oyun
    // başka izi açtıysa "dublajı eksik" (metinsiz_eksik tr ile kurulu sürüme BİRLİKTE bakar).
    AcquireSRWLockExclusive(&g_ck);                 // "son çalan": Tab ve listeler bunu görür
    int kez = 1; bool cok = false; ULONGLONG su = GetTickCount64();
    for (auto i = g_calan.begin(); i != g_calan.end(); ++i) if (!_stricmp(i->ses.c_str(), ses.c_str())) { kez = i->kez + 1; cok = i->tr == tr && i->cogu_caldi(su); g_calan.erase(i); break; }
    g_calan.push_front({ses, su, kez, ms, tr}); g_calan.front().video = tutamac; g_calan.front().cok = cok; if (g_calan.size() > 200) g_calan.pop_back();
    ReleaseSRWLockExclusive(&g_ck);
    gunluk("video satiri: %s (%u ms, %u ses izi, italyanca iz %d)", ses.c_str(), ms, iz, tr);
}
static void video_satirlarini_ekle() {              // çizim iş parçacığı, her kare: bekleyen video satırları listeye
    AcquireSRWLockExclusive(&g_vdk); std::vector<Satir> y; y.swap(g_video_bekleyen); ReleaseSRWLockExclusive(&g_vdk);
    if (y.empty()) return;
    AcquireSRWLockExclusive(&g_vk);
    for (auto& x : y) if (!g_dizin.count(kucuk(x.ses))) { g_dizin[kucuk(x.ses)] = (int)g_satir.size(); g_satir.push_back(x); AcquireSRWLockExclusive(&g_vdk); g_video_satir.push_back(x); ReleaseSRWLockExclusive(&g_vdk); }
    ReleaseSRWLockExclusive(&g_vk);
}
static void video_kaydet(const char* yol, unsigned bayrak, void* tutamac) {
    if (!yol) return;
    const char* a = yol; for (const char* q = yol; *q; q++) if (*q == '\\' || *q == '/') a = q + 1;
    static const char* DIL[] = {"İngilizce", "Fransızca", "İtalyanca", "Almanca", "İspanyolca", "Japonca"};
    std::string izler, dil;
    if (bayrak & 0x4000) for (unsigned i = 0; i < g_bink_adet; i++) {
        izler += (i ? "," : "") + std::to_string(g_bink_izler[i]); dil += std::string(i ? "+" : "") + (g_bink_izler[i] < 6 ? DIL[g_bink_izler[i]] : "?");
    } else { izler = "-"; dil = "varsayılan iz"; }
    if (strstr(a, "_ita") || strstr(a, "_ITA")) dil += " (İtalyanca dosya)";
    gunluk("VIDEO: %s bayrak 0x%08x izler %s", a, bayrak, izler.c_str());
    int ita = 0; if (bayrak & 0x4000) for (unsigned i = 0; i < g_bink_adet; i++) if (g_bink_izler[i] == 2) ita = 1;
    video_satiri(yol, a, ita, tutamac);
}
static void video_bitti(void* h) {                  // atlanan ya da biten video: gerçek bitiş anı (yoksa boyu kadar "çalıyor" sayılırdı)
    ULONGLONG su = GetTickCount64(); AcquireSRWLockExclusive(&g_ck);
    for (auto& x : g_calan) if (x.video == h) {
        x.video = nullptr; if (x.dur_bas) { if (su > x.dur_bas) x.dur_toplam += su - x.dur_bas; x.dur_bas = 0; }   // duraklatılmışken kapandı
        if (!x.bitti) x.bitti = su;
    }
    ReleaseSRWLockExclusive(&g_ck);
}
// Oyun arkaya geçince (alt-tab) videoyu BinkPause ile duraklatır: o süre çalmış sayılmaz, videonun bitişi de o kadar ileri kayar (0.11)
static int __stdcall k_bink_dur(void* h, int dur) { int r = a_bink_dur(h, dur); __try { if (h) kanal_dur_guncelle(h, dur != 0, true); } __except (EXCEPTION_EXECUTE_HANDLER) {} return r; }
static void __stdcall k_bink_kapa(void* h) { __try { if (h) video_bitti(h); } __except (EXCEPTION_EXECUTE_HANDLER) {} a_bink_kapa(h); }
static void* __stdcall k_bink_ac(const char* ad, unsigned bayrak) { void* h = a_bink_ac(ad, bayrak); __try { if (h && !(bayrak & 0x04800000) ) video_kaydet(ad, bayrak, h); } __except (EXCEPTION_EXECUTE_HANDLER) {} return h; }   // bellekten/tutamaçtan açılışta 'ad' dizgi değil
// Her yeni ses başlayınca, oyunun kendi ses iş parçacığında: kanalı artık çalmayan kayıtların bitiş anı yazılır. Çalma çağrısından SONRA
// bakılır: aynı akıştan yeni ses açılırken FMOD öncekini o çağrının içinde durdurur. Böylece yarıda kesilen uzun kayıt, ondan sonra
// başlayıp biten sözün yerine işaretlenmez. (Çalmayan kanal kayıttan ayrılır; bakılan yalnız çalanlardır, birkaç tane.)
static void kanallari_yokla(bool kapat) {            // kapat = false: yalnız "hâlâ çalıyor" ve "sustu" anlarını yazar
    if (!f_caliyor) return;                         // isPlaying yoksa hiçbir ses "bitti" sayılmaz (boyuna güvenilir)
    ULONGLONG su = GetTickCount64();
    std::vector<std::pair<void*, ULONGLONG>> k; AcquireSRWLockShared(&g_ck); for (auto& x : g_calan) if (x.kanal) k.push_back({x.kanal, x.an}); ReleaseSRWLockShared(&g_ck);
    for (auto& q : k) {                             // oyunun ses iş parçacığı ile yardımcı iş parçacığı birlikte çağırabilir: anlar geriye yazılmaz
        bool caliyor = kanal_caliyor_mu(q.first); if (!caliyor && kapat) { kanal_ayir(q.first, q.second); continue; }
        AcquireSRWLockExclusive(&g_ck);
        for (auto& x : g_calan) if (x.kanal == q.first && x.an == q.second) { if (!caliyor) { if (!x.sustu) x.sustu = su; } else if (su > x.canli) { x.canli = su; x.sustu = 0; } }
        ReleaseSRWLockExclusive(&g_ck);
    }
}
static int __stdcall k_play(void* s, int k, void* ses, bool bekle, void** c) {
    g_sistem = s; int canli = 0; void* yeni = nullptr; void* kanal = nullptr; if (!c) c = &kanal;
    if (ses) __try { yeni = canli_ac(s, ses, &canli); } __except (EXCEPTION_EXECUTE_HANDLER) { yeni = nullptr; canli = 0; }
    int r = a_play(s, k, yeni ? yeni : ses, bekle, c);
    if (yeni && r) { f_birak(yeni); yeni = nullptr; canli = 0; r = a_play(s, k, ses, bekle, c); }      // bizimki çalınamadı → oyununki
    if (!r && *c) {
        if (a_kanal_dur) dur_kumesi(*c, false);  // aynı kanal tutamacı yeni sese verildi: eski "duraklatılmış" kaydı geçersiz
        __try { kanal_ayir(*c, 0, !f_caliyor); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    if (yeni) canli_sakla(yeni, *c);
    __try { kanallari_yokla(true); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    if (InterlockedIncrement(&g_play_say) == 1) gunluk("ilk playSound (sonuc %d)", r);
    if (!r && ses) __try { calan_kaydet(ses, yeni ? yeni : ses, r, canli, *c, bekle && a_kanal_dur); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return r;
}
// Oyun sesin uzunluğunu ASIL sesten sorarsa Türkçesinin uzunluğunu söyle (yoksa uzun Türkçe cümle erken kesilebilir).
static void canli_boy(void* ses, unsigned* b) { Canli y; if (canli_bul(ses, &y)) *b = y.ms; }
static int __stdcall k_boy(void* ses, unsigned* b, unsigned birim) {
    int r = f_boy(ses, b, birim);
    __try { if (!r && b && birim == 1) canli_boy(ses, b); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return r;
}

// Toplulukta WAV YOK (668 sesin WAV'ı 900 MB'ı aşar) → satirlar.tsv'de yol "fsb:<oyuna göre yol>#<alt ses sırası>"
// biçiminde: Türkçesi kurulu dublajın .ita_fsb bankasından, İngilizcesi oyunun kendi .fsb bankasından. Oyunun FMOD'u
// ile çalınır: System::createStream (asıl, kancasız) → Sound::getSubSound(sıra) → System::playSound (asıl: bizim k_play
// kancasına girmez).
typedef int (__stdcall *FnAlt)(void* ses, int sira, void** alt);
typedef int (__stdcall *FnKanalStop)(void* kanal);
static FnAlt f_alt; static FnKanalStop f_kanal_stop;
static std::wstring g_oyun_kok;                     // oyunun klasörü (DLL Build/Final içinde → iki üst klasör), sonda ters bölü var
static void* g_fsb_ses = nullptr; static void* g_fsb_kanal = nullptr;   // yalnız yardımcı iş parçacığı dokunur
// ÇALIYOR GÖSTERGESİ: bankadan çalınan seste süre TAHMİN edilmez, FMOD'a sorulur (Channel::isPlaying, yardımcı iş
// parçacığı 200 ms'de bir); bitince 0 olur ve akış bırakılır.
static volatile LONG g_fsb_caliyor = 0;
static int fsb_caliyor_mu(bool* c) { __try { return f_caliyor(g_fsb_kanal, c); } __except (EXCEPTION_EXECUTE_HANDLER) { return 999; } }
static int fsb_ac_cal(const wchar_t* yol, int sira, void** ana, void** kanal) {   // C++ nesnesi yok: __try kullanılabilir
    __try {
        void* alt = nullptr; *ana = nullptr; *kanal = nullptr;
        // 0x1 LOOP_OFF · 0x8 2D · 0x40 SOFTWARE · 0x01000000 UNICODE (yol UTF-16). createStream: banka belleğe alınmaz, akış.
        int r = a_akis(g_sistem, (const char*)yol, 0x1 | 0x8 | 0x40 | 0x01000000, nullptr, ana);
        if (r || !*ana) return 100 + r;
        r = f_alt(*ana, sira, &alt);
        if (r || !alt) { f_birak(*ana); *ana = nullptr; return 200 + r; }
        r = a_play(g_sistem, -1 /*FMOD_CHANNEL_FREE*/, alt, false, kanal);
        if (r) { f_birak(*ana); *ana = nullptr; return 300 + r; }
        return 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 999; }
}
static void fsb_durdur() {                          // önceki bankadan çalmayı durdur, akışı bırak
    __try { if (g_fsb_kanal && f_kanal_stop) f_kanal_stop(g_fsb_kanal); if (g_fsb_ses && f_birak) f_birak(g_fsb_ses); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
    g_fsb_kanal = nullptr; g_fsb_ses = nullptr; InterlockedExchange(&g_fsb_caliyor, 0);
}
static bool fsb_cal(const std::wstring& ref) {      // ref: "<oyuna göre yol>#<alt ses sırası>"
    size_t h = ref.rfind(L'#'); if (h == std::wstring::npos || !g_sistem || !a_akis || !a_play || !f_alt || !f_birak) { gunluk("cal (banka): hazir degil"); return false; }
    std::wstring yol = g_oyun_kok + ref.substr(0, h); int sira = _wtoi(ref.c_str() + h + 1);
    int r = fsb_ac_cal(yol.c_str(), sira, &g_fsb_ses, &g_fsb_kanal);
    if (r) { gunluk("cal (banka): HATA %d (alt ses %d)", r, sira); g_fsb_ses = g_fsb_kanal = nullptr; return false; }
    InterlockedExchange(&g_fsb_caliyor, 1); return true;
}

// ── 3) KENDİ ÇALMAMIZ: WAV dosyasını Windows çalar (oyunun ses motoruna dokunmaz; oyun duraklamışken de duyulur) ──
static SRWLOCK g_pk = SRWLOCK_INIT; static std::wstring g_cal_istek; static bool g_cal_var = false; static HANDLE g_cal_olay;
static bool g_caliyor = false; static ULONGLONG g_caliyor_bitis = 0;   // pencerede "çalıyor" yazısı (yalnız çizim iş parçacığı)
static bool g_cal_banka = false; static ULONGLONG g_cal_an = 0;   // son istek bankadan mı (gösterge FMOD'dan), ne zaman
static std::string g_cal_ad_istek;                  // günlük için: hangi replik, hangi dil ("ses|tr" / "ses|en")
static void cal(const std::string& yol, float sure, const std::string& ad = "") {
    AcquireSRWLockExclusive(&g_pk); g_cal_istek = genis(yol); g_cal_ad_istek = ad; g_cal_var = true; ReleaseSRWLockExclusive(&g_pk);
    SetEvent(g_cal_olay); g_caliyor = !yol.empty(); g_caliyor_bitis = GetTickCount64() + (ULONGLONG)(sure * 1000) + 300;
    g_cal_banka = yol.compare(0, 4, "fsb:") == 0; g_cal_an = GetTickCount64();
}
// şu an kendi çalmamız sürüyor mu: bankadan çalmada FMOD'un sözü (açılış için 0,8 sn pay), WAV'da tahmini süre
static bool simdi_caliyor() {
    ULONGLONG su = GetTickCount64();
    return g_caliyor && (g_cal_banka ? (g_fsb_caliyor != 0 || su - g_cal_an < 800) : su < g_caliyor_bitis);
}
static std::string g_panel_calan;                   // ayrıntılı panelde çalan: "ses|tr|sürüm" ya da "ses|en" (düğme "Durdur" olur)

  // BGR, alttan üste

static void gonderim_adimi(); static void ad_adimi(); // aşağıda (6c): işaretleri siteye gönder · yazılan ismi sakla
static DWORD WINAPI yardimci(void*) {               // dosya yazma + ses çalma: oyunun iş parçacıkları hiç beklemez
    liste_oku(); kararlar_oku(); canli_guncelle(); InterlockedExchange(&g_liste_hazir, 1);
    for (;;) {
        WaitForSingleObject(g_cal_olay, 200);
        ses_teshis_adimi();
        std::wstring y; bool v; std::string cal_ad;
        AcquireSRWLockExclusive(&g_pk); v = g_cal_var; y.swap(g_cal_istek); cal_ad.swap(g_cal_ad_istek); g_cal_var = false; ReleaseSRWLockExclusive(&g_pk);
        if (!v && g_fsb_kanal && f_caliyor) { bool c = false; if (fsb_caliyor_mu(&c) || !c) fsb_durdur(); }   // bitti → gösterge söner, akış bırakılır
        if (v && !g_sina) fsb_durdur();             // her yeni istek (durdur dahil) önceki bankadan çalmayı keser
        if (v && y.compare(0, 4, L"fsb:") == 0) {   // topluluk: oyunun kendi bankasından
            if (!g_sina) { PlaySoundW(nullptr, nullptr, 0); bool ok = fsb_cal(y.substr(4)); gunluk("cal (banka): %s %s", ok ? "tamam" : "HATA", cal_ad.c_str()); }
            v = false;
        }
        if (v) {
            bool dosya = y.empty() || GetFileAttributesW(y.c_str()) != INVALID_FILE_ATTRIBUTES; BOOL ok = TRUE;
            if (!g_sina) ok = y.empty() ? PlaySoundW(nullptr, nullptr, 0) : PlaySoundW(y.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
            if (!y.empty() || !ok) gunluk("cal: %s", ok && dosya ? "tamam" : "HATA (dosya yok / calinamadi)");
        }
        ad_adimi(); gonderim_adimi();               // ağ isteği EN SONDA: parça arasında basılan ses düğmesi sıradaki parçayı beklemesin
        kuyrugu_yaz();
    }
}

// ── 4) KANCA YARDIMCILARI ─────────────────────────────────────────────────────────────────────────────────────
static bool iat(const char* dll, const char* ad, void* yeni, void** asil) {
    BYTE* b = (BYTE*)GetModuleHandleW(nullptr);
    auto nt = (IMAGE_NT_HEADERS*)(b + ((IMAGE_DOS_HEADER*)b)->e_lfanew);
    auto& y = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!y.VirtualAddress) return false;
    for (auto d = (IMAGE_IMPORT_DESCRIPTOR*)(b + y.VirtualAddress); d->Name; d++) {
        if (_stricmp((char*)b + d->Name, dll) || !d->OriginalFirstThunk) continue;
        auto o = (IMAGE_THUNK_DATA*)(b + d->OriginalFirstThunk); auto t = (IMAGE_THUNK_DATA*)(b + d->FirstThunk);
        for (; o->u1.AddressOfData; o++, t++) {
            if (IMAGE_SNAP_BY_ORDINAL(o->u1.Ordinal) || strcmp((char*)((IMAGE_IMPORT_BY_NAME*)(b + o->u1.AddressOfData))->Name, ad)) continue;
            if ((void*)t->u1.Function == yeni) return true;
            DWORD e; VirtualProtect(&t->u1.Function, sizeof(void*), PAGE_READWRITE, &e);
            if (asil) *asil = (void*)t->u1.Function;
            t->u1.Function = (DWORD_PTR)yeni; VirtualProtect(&t->u1.Function, sizeof(void*), e, &e);
            return true;
        }
    }
    return false;
}
// GECİKMELİ içe aktarma (delay-load): exe dxgi.dll'i ancak ilk çağrıda yükler; adresler ayrı bir tabloda (dizin 13)
// durur. DERS: BioShock dxgi'yi böyle alıyor → normal tabloda bulunamadı, pencere hiç çizilmedi. Yalnız adresi
// değiştiririz; asıl fonksiyonu ilk çağrıda kendimiz yükleriz (DllMain içinde LoadLibrary yasak).
static bool iat_gecikmeli(const char* dll, const char* ad, void* yeni) {
    BYTE* b = (BYTE*)GetModuleHandleW(nullptr);
    auto nt = (IMAGE_NT_HEADERS*)(b + ((IMAGE_DOS_HEADER*)b)->e_lfanew);
    auto& y = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT];
    if (!y.VirtualAddress) return false;
    for (auto d = (IMAGE_DELAYLOAD_DESCRIPTOR*)(b + y.VirtualAddress); d->DllNameRVA; d++) {
        if (!d->Attributes.RvaBased || _stricmp((char*)b + d->DllNameRVA, dll)) continue;
        auto o = (IMAGE_THUNK_DATA*)(b + d->ImportNameTableRVA); auto t = (IMAGE_THUNK_DATA*)(b + d->ImportAddressTableRVA);
        for (; o->u1.AddressOfData; o++, t++) {
            if (IMAGE_SNAP_BY_ORDINAL(o->u1.Ordinal) || strcmp((char*)((IMAGE_IMPORT_BY_NAME*)(b + o->u1.AddressOfData))->Name, ad)) continue;
            DWORD e; VirtualProtect(&t->u1.Function, sizeof(void*), PAGE_READWRITE, &e);
            t->u1.Function = (DWORD_PTR)yeni; VirtualProtect(&t->u1.Function, sizeof(void*), e, &e);
            return true;
        }
    }
    return false;
}
static void* vt_degistir(void* nesne, int sira, void* yeni) {   // COM nesnesinin fonksiyon tablosunda bir girişi değiştir
    void** vt = *(void***)nesne; void* eski = vt[sira]; if (eski == yeni) return nullptr;
    DWORD e; VirtualProtect(&vt[sira], sizeof(void*), PAGE_READWRITE, &e); vt[sira] = yeni; VirtualProtect(&vt[sira], sizeof(void*), e, &e);
    return eski;
}

// ── 5) GİRİŞ: pencere açıkken fare/klavye oyuna gitmez ────────────────────────────────────────────────────────
static decltype(&GetAsyncKeyState) a_gaks = GetAsyncKeyState;
static decltype(&GetKeyState) a_gks = GetKeyState;
static decltype(&SetCursorPos) a_scp = SetCursorPos;
static decltype(&GetCursorPos) a_gcp = GetCursorPos;
static decltype(&ClipCursor) a_clip = ClipCursor;
static decltype(&RegisterRawInputDevices) a_rrid = RegisterRawInputDevices;
static POINT g_don; static RECT g_clip; static bool g_clip_var = false, g_ham_fare = false, g_ham_klavye = false;
// Menü katmanı durumu (6d): g_menu = oyunun Esc menüsü açık; g_menu_ustte = fare katmanın üstünde (tıklama oyuna gitmez)
static volatile bool g_menu = false, g_menu_ustte = false, g_menu_sina = false;
static SHORT WINAPI k_gaks(int v) { return BIZDE ? 0 : a_gaks(v); }
static SHORT WINAPI k_gks(int v) { return BIZDE ? 0 : a_gks(v); }
static BOOL WINAPI k_scp(int x, int y) { return BIZDE ? TRUE : a_scp(x, y); }
static BOOL WINAPI k_gcp(LPPOINT p) { if (BIZDE && p) { *p = g_don; return TRUE; } return a_gcp(p); }
static BOOL WINAPI k_clip(const RECT* r) { g_clip_var = r != nullptr; if (r) g_clip = *r; return BIZDE ? TRUE : a_clip(r); }
static BOOL WINAPI k_rrid(PCRAWINPUTDEVICE d, UINT n, UINT b) {
    for (UINT i = 0; i < n; i++) {
        bool yalniz = (d[i].dwFlags & RIDEV_NOLEGACY) != 0 && !(d[i].dwFlags & RIDEV_REMOVE);   // NOLEGACY: WM_MOUSE*/WM_KEY* üretilmez
        if (d[i].usUsagePage == 1 && d[i].usUsage == 2) g_ham_fare = yalniz;
        if (d[i].usUsagePage == 1 && d[i].usUsage == 6) g_ham_klavye = yalniz;
        gunluk("ham giris: sayfa %d kullanim %d bayrak 0x%lx", d[i].usUsagePage, d[i].usUsage, d[i].dwFlags);
    }
    return a_rrid(d, n, b);
}
// DirectInput aygıtları: pencere açıkken boş durum dön. Aygıtlar tablo (vtable) paylaşır → tablo başına asıl adres saklanır.
typedef HRESULT (__stdcall *FnDurum)(void*, DWORD, void*);
typedef HRESULT (__stdcall *FnVeri)(void*, DWORD, void*, DWORD*, DWORD);
typedef HRESULT (__stdcall *FnAygit)(void*, const GUID&, void**, void*);
typedef HRESULT (__stdcall *FnYalin)(void*); typedef HRESULT (__stdcall *FnIsbirligi)(void*, HWND, DWORD);
struct DiTablo { void** vt; FnDurum durum; FnVeri veri; FnYalin al, birak; FnIsbirligi isb; };
static DiTablo g_di[4]; static int g_di_say = 0; static FnAygit a_aygit;
static DiTablo* di_bul(void* n) { for (int i = 0; i < g_di_say; i++) if (g_di[i].vt == *(void***)n) return &g_di[i]; return nullptr; }
// OYUNUN MENÜ İMLECİ: Windows imlecinden DEĞİL, farenin ham DirectInput hareketlerinden hesaplanıyor (Windows imleci
// pencere kenarına dayanınca ikisi ayrıldı: oyununki (2388,208), Windows'unki (2013,39)). Oyunun okuduğu hareketleri
// biz de toplarız (menü açılınca sıfırlanır) → imlecin yerini aynı hareketlerden hesaplamak için ölçü.
static volatile LONG g_di_x = 0, g_di_y = 0;
static HRESULT __stdcall k_durum(void* n, DWORD b, void* p) {
    HRESULT h = di_bul(n)->durum(n, b, p);
    if (SUCCEEDED(h) && p && (b == 16 || b == 20)) { InterlockedExchangeAdd(&g_di_x, ((LONG*)p)[0]); InterlockedExchangeAdd(&g_di_y, ((LONG*)p)[1]); }   // DIMOUSESTATE(2): lX, lY
    if (BIZDE && SUCCEEDED(h) && p) memset(p, 0, b); return h;
}
static HRESULT __stdcall k_veri(void* n, DWORD b, void* p, DWORD* adet, DWORD f) {
    HRESULT h = di_bul(n)->veri(n, b, p, adet, f);
    if (SUCCEEDED(h) && p && adet && b >= 16) for (DWORD i = 0; i < *adet; i++) {          // tamponlu: DIDEVICEOBJECTDATA {ofs, veri, ...}; X=0, Y=4
        DWORD* o = (DWORD*)((BYTE*)p + i * b); if (o[0] == 0) InterlockedExchangeAdd(&g_di_x, (LONG)o[1]); else if (o[0] == 4) InterlockedExchangeAdd(&g_di_y, (LONG)o[1]);
    }
    if (BIZDE && SUCCEEDED(h) && adet) *adet = 0; return h;
}
static HRESULT __stdcall k_aygit(void* n, const GUID& g, void** c, void* u) {
    HRESULT h = a_aygit(n, g, c, u);
    if (SUCCEEDED(h) && c && *c && !di_bul(*c) && g_di_say < 4) {
        void** vt = *(void***)*c; g_di[g_di_say] = {vt, (FnDurum)vt[9], (FnVeri)vt[10], (FnYalin)vt[7], (FnYalin)vt[8], (FnIsbirligi)vt[13]}; g_di_say++;
        vt_degistir(*c, 9, (void*)k_durum); vt_degistir(*c, 10, (void*)k_veri);
        gunluk("DirectInput aygiti izleniyor");
    }
    return h;
}
// pencere yordamı (WndProc): tekerlek + yazı buradan gelir; açıkken fare/klavye iletileri yutulur
struct Olay { int tur; float a; wchar_t h; int tus; bool bas; };   // 1 tekerlek, 2 harf, 3 tuş
static SRWLOCK g_ok = SRWLOCK_INIT; static std::vector<Olay> g_olay;
static void olay(int tur, float a = 0, wchar_t h = 0, int tus = 0, bool bas = false) {
    AcquireSRWLockExclusive(&g_ok); if (g_olay.size() < 500) g_olay.push_back({tur, a, h, tus, bas}); ReleaseSRWLockExclusive(&g_ok);
}
static WNDPROC a_wp; static bool g_unicode = true;
static void ham_giris(LPARAM l) {                   // oyun yalnız ham giriş istemişse tekerlek ve harfi WM_INPUT'tan çıkar
    RAWINPUT r; UINT b = sizeof r;
    if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &r, &b, sizeof(RAWINPUTHEADER)) == (UINT)-1) return;
    if (r.header.dwType == RIM_TYPEMOUSE && g_ham_fare && (r.data.mouse.usButtonFlags & RI_MOUSE_WHEEL)) olay(1, (short)r.data.mouse.usButtonData / 120.f);
    if (r.header.dwType == RIM_TYPEKEYBOARD && g_ham_klavye) {
        auto& k = r.data.keyboard; bool bas = !(k.Flags & RI_KEY_BREAK); olay(3, 0, 0, k.VKey, bas);
        BYTE d[256] = {}; for (int v : {VK_SHIFT, VK_CONTROL, VK_MENU, VK_RMENU}) if (a_gaks(v) & 0x8000) d[v] = 0x80;
        d[VK_CAPITAL] = (BYTE)(GetKeyState(VK_CAPITAL) & 1);
        wchar_t h[8]; int n = bas ? ToUnicode(k.VKey, k.MakeCode, d, h, 8, 0) : 0;
        for (int i = 0; i < n; i++) if (h[i] >= 32) olay(2, 0, h[i]);
    }
}
static LRESULT CALLBACK k_wp(HWND w, UINT m, WPARAM a, LPARAM l) {
    if (BIZDE) switch (m) {
        case WM_INPUT: ham_giris(l); return DefWindowProcW(w, m, a, l);
        case WM_MOUSEWHEEL: olay(1, (short)HIWORD(a) / 120.f); return 0;
        case WM_CHAR: {
            wchar_t h = (wchar_t)a;
            if (!g_unicode && a >= 128) { char c = (char)a; MultiByteToWideChar(CP_ACP, 0, &c, 1, &h, 1); }
            if (h >= 32) olay(2, 0, h);
            return 0; }
        case WM_KEYDOWN: case WM_SYSKEYDOWN:
            if (m == WM_SYSKEYDOWN && a == VK_F4) break;                 // Alt+F4 oyuna
            if (!(l & 0x40000000)) olay(3, 0, 0, (int)a, true); return 0;   // yineleme iletisi alınmaz (ImGui kendisi yineler; geç kalanı yeni basış sayılıyordu); harfi oyunun TranslateMessage'i WM_CHAR olarak üretir
        case WM_KEYUP: case WM_SYSKEYUP: olay(3, 0, 0, (int)a, false); return 0;
        case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK: case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_XBUTTONDOWN: case WM_XBUTTONUP: return 0;
        case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(nullptr); return TRUE; } break;   // imleci pencere kendisi çizer
    }
    return g_unicode ? CallWindowProcW(a_wp, w, m, a, l) : CallWindowProcA(a_wp, w, m, a, l);
}
static bool g_yalniz_tr = false, g_yalniz_isaret = false;
static int g_isaret_tusu = VK_TAB; static std::string g_tus_adi = "Tab"; static volatile LONG g_isaret_iste = 0;   // iste: yalnız sınama
// İLETİ SÜZGECİ. Oyunun PeekMessage çağrısını kancalarız: panel açıkken klavye/fare iletisi oyuna ulaşmadan bize geçer
// (harf için TranslateMessage'ı biz çağırırız), oyun boş ileti (WM_NULL) görür.
static decltype(&PeekMessageW) a_pmw = PeekMessageW; static decltype(&PeekMessageA) a_pma = PeekMessageA;
static HWND g_klavye_penceresi = nullptr;           // oyunun klavye iletilerini alan pencere (Esc'yi buraya göndeririz)
static void ileti_suz(MSG* m, bool unicode) {
    UINT i = m->message;
    if (i == WM_KEYDOWN && m->wParam == VK_ESCAPE && !(m->lParam & 0x40000000)) an_yaz(&g_tus_an, GetTickCount64()); // kısa Esc vuruşu
    if (i == WM_KEYDOWN || i == WM_KEYUP) {
        if (m->hwnd && m->hwnd != g_klavye_penceresi) {
            g_klavye_penceresi = m->hwnd; char a[64] = ""; GetClassNameA(m->hwnd, a, 64);
            gunluk("klavye iletisi penceresi: %p sinif '%s' (cizim penceresi %p, %s)", (void*)m->hwnd, a, (void*)g_pencere, m->hwnd == g_pencere ? "AYNI" : "FARKLI");
        }
    }
    if (BIZDE) {
        switch (i) {
            case WM_KEYDOWN: case WM_SYSKEYDOWN:
                if (i == WM_SYSKEYDOWN && m->wParam == VK_F4) return;         // Alt+F4 oyuna
                if (g_menu_fare && m->wParam == VK_ESCAPE && !(m->lParam & 0x40000000)) InterlockedExchange(&g_menu_fare_birak, 1);   // Esc oyuna GİTMEZ (menüsü kapanmasın), fare geri verilir
                TranslateMessage(m); if (!(m->lParam & 0x40000000)) olay(3, 0, 0, (int)m->wParam, true); m->message = WM_NULL; return;   // yineleme: k_wp'deki gibi alınmaz
            case WM_KEYUP: case WM_SYSKEYUP: olay(3, 0, 0, (int)m->wParam, false); m->message = WM_NULL; return;
            case WM_CHAR: case WM_SYSCHAR: {
                wchar_t h = (wchar_t)m->wParam;
                if (!unicode && m->wParam >= 128) { char c = (char)m->wParam; MultiByteToWideChar(CP_ACP, 0, &c, 1, &h, 1); }
                if (h >= 32) olay(2, 0, h);
                m->message = WM_NULL; return; }
            case WM_MOUSEWHEEL: olay(1, (short)HIWORD(m->wParam) / 120.f); m->message = WM_NULL; return;
            case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK: case WM_RBUTTONDOWN: case WM_RBUTTONUP:
            case WM_RBUTTONDBLCLK: case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_XBUTTONDOWN: case WM_XBUTTONUP: m->message = WM_NULL; return;
        }
    }
}
static BOOL WINAPI k_pmw(LPMSG m, HWND h, UINT a, UINT b, UINT f) { BOOL r = a_pmw(m, h, a, b, f); if (r && m && (f & PM_REMOVE)) ileti_suz(m, true); return r; }
static BOOL WINAPI k_pma(LPMSG m, HWND h, UINT a, UINT b, UINT f) { BOOL r = a_pma(m, h, a, b, f); if (r && m && (f & PM_REMOVE)) ileti_suz(m, false); return r; }
static bool g_son_sec = false;                      // pencere her açılışta EN SON çalan repliği seçili getirsin (hızlı düzeltme)
static bool notlari_yaz();                          // aşağıda: yazılmakta olan notları kaydet
static void fareyi_pencereye_kilitle() {            // panel açıkken fare oyun penceresinden çıkmasın (dışarı tıklama oyunu odaksız bırakıyordu)
    RECT r; POINT a{0, 0}; if (g_sina || !GetClientRect(g_pencere, &r) || !ClientToScreen(g_pencere, &a)) return;
    OffsetRect(&r, a.x, a.y); a_clip(&r);
}
static void menu_fare(bool al) {                    // Esc menüsünde fareyi al / oyuna geri ver
    if (al == (g_menu_fare != 0)) return;
    if (al) { a_gcp(&g_don); fareyi_pencereye_kilitle(); InterlockedExchange(&g_menu_fare, 1); }
    else { InterlockedExchange(&g_menu_fare, 0); a_clip(g_clip_var ? &g_clip : nullptr); if (!g_sina) a_scp(g_don.x, g_don.y); }
    AcquireSRWLockExclusive(&g_ok); g_olay.clear(); ReleaseSRWLockExclusive(&g_ok);
    gunluk("menude fare %s", al ? "bizde" : "oyunda");
}
static void ac_kapat() {
    if (!g_acik && g_kip == KIP_KAPALI) return;     // kapalı kipte panel yok
    if (!g_acik && g_menu_fare) { InterlockedExchange(&g_menu_fare, 0); if (!g_sina) a_scp(g_don.x, g_don.y); }   // menüden panele: fare zaten bizde, konumu panel yeniden saklar
    if (!g_acik) { a_gcp(&g_don); fareyi_pencereye_kilitle(); liste_degistiyse_oku(); AcquireSRWLockShared(&g_vk); canli_guncelle(); ReleaseSRWLockShared(&g_vk); g_son_sec = true; g_yalniz_isaret = false; InterlockedExchange(&g_acik, 1); }   // F7: süzgeçsiz; menüden açılınca menü süzgeci açar
    else {
        notlari_yaz(); InterlockedExchange(&g_acik, 0); cal("", 0); a_clip(g_clip_var ? &g_clip : nullptr); if (!g_sina) a_scp(g_don.x, g_don.y);
    }
    AcquireSRWLockExclusive(&g_ok); g_olay.clear(); ReleaseSRWLockExclusive(&g_ok);
}

// ── 6) PENCERE İÇERİĞİ ────────────────────────────────────────────────────────────────────────────────────────
static std::map<std::string, ImVec2> g_yer;         // yalnız sınama: öğelerin ekrandaki yeri
static void iz(const std::string& ad) {
    if (!g_sina) return;
    ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax(); g_yer[ad] = ImVec2((a.x + b.x) / 2, (a.y + b.y) / 2);
}
static bool dugme(const char* yazi, const std::string& ad) { bool r = ImGui::Button(yazi); iz(ad); return r; }
static const ImVec4 YESIL(0.45f, 0.85f, 0.50f, 1), SARI(0.95f, 0.80f, 0.35f, 1), KIRMIZI(0.98f, 0.45f, 0.42f, 1), SOLUK(0.60f, 0.62f, 0.66f, 1), BEYAZ(1, 1, 1, 1);
// SORUN ETİKETİ: iki tane. VARSAYILAN BOŞ: oyuncu seçmezse boş kalır ("işaretlenip işaretlenmediği de bir veri: ne
// kadar dikkat ediliyor"). Ayrıntı (aksan, telaffuz, efekt yok …) not alanına yazılır. Eski dokuz etiket
// kararlar.tsv'de okunmaya devam eder; sunucu da kabul eder.
static const char* ETIKET[] = {"Dublaj sorunlu", "Metin sorunlu"};

static std::string g_secili;                        // penceredeki ses adı
static int g_surum = 0;                             // incelenen sürüm
static char g_ara[80] = "";
struct NotAlani { std::string ses; int surum; char y[400]; };
static std::map<std::string, NotAlani> g_notlar;    // açık not kutuları (yazarken bellekte; kutudan çıkınca / pencere kapanınca kaydedilir)
static const int SES_YERI = 4;                      // her replikte gösterilen ses yeri

static void sec(const Satir& s) {
    g_secili = s.ses; if (satir_altyazi(s)) { g_surum = 0; return; }     // altyazı değerlendirmesi: ses sürümü yok (kayıt sürüm 0)
    g_surum = oyundaki(s) ? oyundaki(s) : etkin_surum(s);
    if (!g_surum && !s.surumler.empty()) g_surum = s.surumler[0].no;
}
static void soluk(const char* b, ...) {
    va_list a; va_start(a, b); ImGui::PushStyleColor(ImGuiCol_Text, SOLUK); ImGui::PushTextWrapPos(0); ImGui::TextV(b, a);
    ImGui::PopTextWrapPos(); ImGui::PopStyleColor(); va_end(a);
}
static std::string kisalt(const std::string& s, size_t n) {
    if (s.size() <= n) return s;
    while (n && ((uint8_t)s[n] & 0xC0) == 0x80) n--;             // UTF-8 harfini ortadan bölme
    return s.substr(0, n) + "…";
}
// Yazı alanı: ImGui, Esc'te alanı ESKİ haline döndürür; panelde Esc "menüye dön" demek, yazılan not ya da isim silinmesin.
static bool yazi_alani(const char* id, const char* ipucu, char* y, size_t n) {
    std::string once = y; bool d = ImGui::InputTextWithHint(id, ipucu, y, n);
    if (ImGui::IsItemDeactivated() && ImGui::IsKeyPressed(ImGuiKey_Escape, false) && once != y) { strncpy(y, once.c_str(), n - 1); y[n - 1] = 0; d = true; }
    return d;
}
static float satir_boyu() { return ImGui::GetTextLineHeight() * 2 + 10; }
static void satir_goster(const Satir& s, const char* on, int kimlik) {     // soldaki listenin iki satırlık bir öğesi
    ImGui::PushID(kimlik);
    if (ImGui::Selectable("##s", g_secili == s.ses, 0, ImVec2(0, satir_boyu()))) sec(s);
    iz("satir:" + s.ses);
    ImVec2 p = ImGui::GetItemRectMin(); auto* c = ImGui::GetWindowDrawList(); float x = p.x + 4;
    auto yaz = [&](const ImVec4& r, const std::string& t) { c->AddText(ImVec2(x, p.y + 2), ImGui::GetColorU32(r), t.c_str()); x += ImGui::CalcTextSize(t.c_str()).x + 10; };
    c->PushClipRect(p, ImGui::GetItemRectMax(), true);
    bool alt = satir_altyazi(s);                    // altyazı kipi: durum yazıları sürüm 0 kaydından
    auto r = g_rapor.find(anahtar(s.ses, alt ? 0 : oyundaki(s) ? oyundaki(s) : etkin_surum(s)));
    // 0.7: Türkçe çalmıyor → eksik + altyazı durumu sürüm 0 kaydından
    bool yok = eksik_satiri(s); auto r0 = yok ? g_rapor.find(anahtar(s.ses, 0)) : g_rapor.end();
    bool alt_sor = r0 != g_rapor.end() && r0->second.sorunlu();
    bool isa = (r != g_rapor.end() && r->second.sorunlu()) || alt_sor, eks = yok && eksik_mi(s.ses); // eski "eksik" yalnız hâlâ Türkçesizse
    if (isa || eks) yaz(KIRMIZI, "×");              // işaretli: kırmızı X (Latin-1'de var, yazı tipinde çıkar)
    if (*on) yaz(SOLUK, on);
    yaz(BEYAZ, s.konusan.empty() ? "?" : s.konusan);
    char v[32]; sprintf(v, "Türkçe v%03d", oyundaki(s));
if (yok) yaz(SARI, "Türkçe seslendirilmedi");
    if (eks) yaz(KIRMIZI, "dublajı eksik");
    if (alt_sor) yaz(KIRMIZI, "altyazı sorunlu");
    if (r0 != g_rapor.end() && !r0->second.notu.empty()) yaz(SOLUK, "açıklamalı");
    if (r != g_rapor.end() && r != r0) {
        if (r->second.onay) yaz(YESIL, "onaylı"); else if (r->second.sorunlu()) yaz(KIRMIZI, "sorunlu"); else if (r->second.calindi) yaz(SOLUK, "çalındı, gönderildi");
        if (!r->second.notu.empty()) yaz(SOLUK, "açıklamalı");
        if (r->second.yeniden) yaz(SARI, "yeniden üretilecek");
    }
    if (s.tr.empty() && s.en.empty()) c->AddText(ImVec2(p.x + 4, p.y + 5 + ImGui::GetTextLineHeight()), ImGui::GetColorU32(SOLUK), s.video ? "(video, altyazısı yok)" : "(altyazısı yok)");
    else c->AddText(ImVec2(p.x + 4, p.y + 5 + ImGui::GetTextLineHeight()), ImGui::GetColorU32(BEYAZ), kisalt(s.tr.empty() ? s.en : s.tr, 110).c_str());
    c->PopClipRect();
    ImGui::PopID();
}
static std::string birlestir(const std::set<std::string>& k) {
    std::string o; for (auto e : k) { for (char& c : e) if (c == '|' || c == '\t') c = '/'; o += (o.empty() ? "" : "|") + e; } return o;
}
// ETİKET / KELİME = SORUNLU: sunucu yalnız isaret / isaret_geri / calindi kayıtlarının sonuncusunu sayar. "calindi"
// gönderilmiş repliğe yalnız etiket konunca oyuncu × görüyor, sunucuda "calindi" kalıyordu → etiket ya da kelime
// konunca işaret de yazılır, işaret kalkınca onlar da kalkar. Etiketle KENDİLİĞİNDEN gelen işaret, son etiket / kelime
// geri alınınca da kendiliğinden kalkar. Oyuncunun kendi bastığı × kalır. Yalnız bu oturum bilinir: yeniden açılınca
// işaret durur.
static std::set<std::string> g_oto_isaret;          // anahtar(ses, sürüm) · yalnız çizim iş parçacığı
static bool rapor_kaydet(const std::string& ses, int surum, const Rapor r) {     // her tıklama anında kaydedilir; r: KOPYA (karar_yaz g_rapor'u değiştirir); dönüş: yazıldı mı
    const std::string an = anahtar(ses, surum); const Rapor once = g_rapor[an];
    if (!r.isaret && r.sorunlu()) { if (!karar_yaz(ses, "isaret", surum)) return false; g_oto_isaret.insert(an); }      // yazılamadıysa etiket de yazılmaz (işaretsiz etiket kalmasın)
    if (!karar_yaz(ses, "rapor", surum, birlestir(r.etiket), birlestir(r.kelime), r.notu, 0)) return false;
    if (r.isaret && (!once.etiket.empty() || !once.kelime.empty()) && r.etiket.empty() && r.kelime.empty() && g_oto_isaret.count(an)) { if (!karar_yaz(ses, "isaret_geri", surum)) return false; g_oto_isaret.erase(an); }
    g_durum = "Kaydedildi"; return true;
}
static bool isaret_kaldir(const std::string& ses, int surum, const Rapor r) {     // r: KOPYA (karar_yaz g_rapor'u değiştirir); not kalır
    if (!r.etiket.empty() || !r.kelime.empty()) if (!karar_yaz(ses, "rapor", surum, "", "", r.notu, 0)) return false;
    if (!karar_yaz(ses, "isaret_geri", surum)) return false;
    g_oto_isaret.erase(anahtar(ses, surum)); return true;        // bundan sonra konan × oyuncunun kendisinin (yazılamadıysa bilgi silinmez)
}
static bool not_yaz(NotAlani& n) {                  // dönüş: kaydedilmemiş not kalmadı
    Rapor r = g_rapor[anahtar(n.ses, n.surum)]; std::string y = n.y; for (char& c : y) if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    if (y == r.notu) return true; r.notu = y; return rapor_kaydet(n.ses, n.surum, r);
}
static bool notlari_yaz() { for (auto n = g_notlar.begin(); n != g_notlar.end();) if (not_yaz(n->second)) n = g_notlar.erase(n); else ++n; return g_notlar.empty(); }      // yazılamayan not bellekte kalır, sonra yeniden denenir

// Bir ses yeri (kart): solda çal + "Sorunlu", sağda isteğe bağlı sorun etiketleri, altında açıklama. Toplulukta yalnız
// oyunda duyulan sürümün kartı var
static void ses_karti(const Satir& s, const Surum* x, int sira) {
    ImGui::PushID(sira);
    bool bu = x && x->no == g_surum; float satir = ImGui::GetFrameHeightWithSpacing();
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.10f, 0.11f, 0.14f, 1));
    ImGui::BeginChild("kart", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY);
    if (!x) { ImGui::AlignTextToFramePadding(); ImGui::TextColored(SOLUK, "Ses %d: henüz üretilmedi", sira); ImGui::Dummy(ImVec2(0, satir * 0.2f)); }
    else {
        std::string no = std::to_string(x->no); Rapor r = g_rapor[anahtar(s.ses, x->no)]; bool yaz = false, dosya = !x->dosya.empty();
        const ImGuiStyle& st = ImGui::GetStyle();
        float sol = ImGui::CalcTextSize("Çal× Sorunlu").x + st.FramePadding.x * 10 + st.ItemSpacing.x * 5 + 30;
        float x0 = ImGui::GetCursorPosX();
        ImGui::BeginGroup();                        // SOL: çal + sorunlu (+ seç / onay)
        std::string pc = s.ses + "|tr|" + no; bool calan = simdi_caliyor() && g_panel_calan == pc;
        char ad[32]; strcpy(ad, calan ? "Durdur" : "Çal");
        ImGui::BeginDisabled(!dosya);
        bool boya = calan; if (boya) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.42f, 0.62f, 1));
        bool b = dugme(ad, "cal:" + no); if (boya) ImGui::PopStyleColor(); ImGui::EndDisabled();
        if (b) { g_surum = x->no; if (calan) cal("", 0); else { cal(x->dosya, x->sure, s.ses + "|tr"); g_panel_calan = pc; } }
        ImGui::SameLine();                          // SORUNLU: Tab ile oyunda konan işaretin aynısı
        bool sor = r.sorunlu(); ImGui::PushStyleColor(ImGuiCol_Button, sor ? ImVec4(0.62f, 0.20f, 0.18f, 1) : ImVec4(0.18f, 0.20f, 0.25f, 1));
        bool sb = dugme(sor ? "× Sorunlu" : "Sorunlu", "sorunlu:" + no); ImGui::PopStyleColor();
        if (sb && (sor ? isaret_kaldir(s.ses, x->no, r) : karar_yaz(s.ses, "isaret", x->no))) {
            g_surum = x->no; g_durum = sor ? "İşaret kaldırıldı" : "Sorunlu olarak işaretlendi";
        }
        ImGui::EndGroup();
        ImGui::SameLine(x0 + sol); ImGui::BeginGroup();      // SAĞ: sorun etiketleri (isteğe bağlı; basınca kırmızı)
        float sag = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x; bool ilk = true;
        for (const char* et : ETIKET) {
            float g = ImGui::CalcTextSize(et).x + st.FramePadding.x * 2;
            if (!ilk) { ImGui::SameLine(0, 6); if (ImGui::GetCursorScreenPos().x + g > sag) ImGui::NewLine(); }
            ilk = false; bool v = r.etiket.count(et) != 0;
            ImGui::PushStyleColor(ImGuiCol_Button, v ? ImVec4(0.62f, 0.20f, 0.18f, 1) : ImVec4(0.18f, 0.20f, 0.25f, 1));
            if (dugme(et, "etiket:" + no + ":" + et)) { if (v) r.etiket.erase(et); else r.etiket.insert(et); yaz = true; g_surum = x->no; }
            ImGui::PopStyleColor();
        }
        if (!r.kelime.empty()) { std::string k; for (auto& w : r.kelime) k += " " + w.substr(w.find(':') + 1); ImGui::TextColored(KIRMIZI, "kelime:%s", k.c_str()); }
        ImGui::EndGroup();
        std::string an = anahtar(s.ses, x->no); auto n = g_notlar.find(an);
        if (n == g_notlar.end()) { NotAlani y; y.ses = s.ses; y.surum = x->no; strncpy(y.y, r.notu.c_str(), sizeof y.y - 1); y.y[sizeof y.y - 1] = 0; n = g_notlar.emplace(an, y).first; }
        ImGui::SetNextItemWidth(-1);
        yazi_alani("##not", "ayrıntı ya da öneri: aksan, telaffuz, efekt olmamış, doğru çeviri … (isteğe bağlı)", n->second.y, sizeof n->second.y); iz("not:" + no);
        bool nbitti = ImGui::IsItemDeactivatedAfterEdit();
        if (yaz) rapor_kaydet(s.ses, x->no, r);
        if (nbitti) not_yaz(n->second);
    }
    ImGui::EndChild(); ImGui::PopStyleColor(); ImGui::PopID();
}
// EKSİK DUBLAJ KARTI (0.7): Türkçe çalmayan replik. "Dublajı eksik" = Tab'ın yazdığı kaydın aynısı (eksik / eksik_geri, sürüm 0).
static void eksik_karti(const Satir& s) {
    ImGui::PushID("eksik"); ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.10f, 0.11f, 0.14f, 1));
    ImGui::BeginChild("kart", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY);
    bool e = eksik_mi(s.ses);
    ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("Dublaj"); ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, e ? ImVec4(0.62f, 0.20f, 0.18f, 1) : ImVec4(0.18f, 0.20f, 0.25f, 1));
    bool b = dugme(e ? "× Dublajı eksik" : "Dublajı eksik", "eksik:0"); ImGui::PopStyleColor();
    if (b && karar_yaz(s.ses, e ? "eksik_geri" : "eksik", 0)) g_durum = e ? "Eksik dublaj işareti kaldırıldı" : "Dublajı eksik diye işaretlendi";
    ImGui::SameLine(); ImGui::AlignTextToFramePadding();
    ImGui::TextColored(SOLUK, "Bu replik oyunda Türkçe çalmıyor. Seslendirilmesini istiyorsan işaretle.");
    ImGui::EndChild(); ImGui::PopStyleColor(); ImGui::PopID();
}
// ALTYAZI kipinin tek kartı: değerlendirilen ses değil altyazı METNİ (kayıt sürüm 0). Çal düğmesi, sorun etiketi (sürüm 0 zaten
// "metin" demek), sürüm seçimi yok; "Sorunlu" + açıklama kalır. Yanlış kelime yukarıdaki metinden işaretlenir.
// 0.7: dublaj kipinde Türkçe çalmayan replikte de bu kart çıkar (altyazı Türkçe olabilir ya da hiç çevrilmemiş olabilir).
static void altyazi_karti(const Satir& s) {
    ImGui::PushID("altyazi"); ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.10f, 0.11f, 0.14f, 1));
    ImGui::BeginChild("kart", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY);
    Rapor r = g_rapor[anahtar(s.ses, 0)];
    bool metinsiz = altyazi_yok(s);                 // altyazısı olmayan satırda "Sorunlu" anlamsız: yalnız açıklama
    ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted(metinsiz ? "Açıklama" : "Altyazı");
    if (!metinsiz) {
        bool sor = r.sorunlu(); ImGui::SameLine(); ImGui::PushStyleColor(ImGuiCol_Button, sor ? ImVec4(0.62f, 0.20f, 0.18f, 1) : ImVec4(0.18f, 0.20f, 0.25f, 1));
        bool sb = dugme(sor ? "× Sorunlu" : "Sorunlu", "sorunlu:0"); ImGui::PopStyleColor();   // Tab ile oyunda konan işaretin aynısı
        if (sb && (sor ? isaret_kaldir(s.ses, 0, r) : karar_yaz(s.ses, "isaret", 0))) g_durum = sor ? "İşaret kaldırıldı" : "Altyazı sorunlu olarak işaretlendi";
    }
    if (!r.kelime.empty()) { std::string k; for (auto& w : r.kelime) k += " " + w.substr(w.find(':') + 1); ImGui::SameLine(); ImGui::AlignTextToFramePadding(); ImGui::TextColored(KIRMIZI, "kelime:%s", k.c_str()); }
    std::string an = anahtar(s.ses, 0); auto n = g_notlar.find(an);
    if (n == g_notlar.end()) { NotAlani y; y.ses = s.ses; y.surum = 0; strncpy(y.y, r.notu.c_str(), sizeof y.y - 1); y.y[sizeof y.y - 1] = 0; n = g_notlar.emplace(an, y).first; }
    ImGui::SetNextItemWidth(-1);
    const char* ip = altyazi_yok(s) ? "altyazısı yok: ne söylendiği, altyazı gerekli mi … (isteğe bağlı)"
                   : s.tr.empty() ? "altyazı çevrilmemiş: doğru çeviri önerisi … (isteğe bağlı)"
                   : "ayrıntı ya da öneri: yanlış anlam, yazım hatası, doğru çeviri … (isteğe bağlı)";
    yazi_alani("##not", ip, n->second.y, sizeof n->second.y); iz("not:0");
    if (ImGui::IsItemDeactivatedAfterEdit()) not_yaz(n->second);
    ImGui::EndChild(); ImGui::PopStyleColor(); ImGui::PopID();
}
static void ayrinti(const Satir& s) {
    bool alt = satir_altyazi(s);
    ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted(s.konusan.empty() ? "Konuşan bilinmiyor" : s.konusan.c_str());
    if (!s.en_wav.empty()) {
        ImGui::SameLine(); bool calan = simdi_caliyor() && g_panel_calan == s.ses + "|en";
        if (calan) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.42f, 0.62f, 1));
        bool b = dugme(calan ? "İngilizcesini durdur" : "İngilizcesini çal", "en"); if (calan) ImGui::PopStyleColor();
        if (b) { if (calan) cal("", 0); else { cal(s.en_wav, 60, s.ses + "|en"); g_panel_calan = s.ses + "|en"; } }
    }
    if (!alt || !s.en_wav.empty()) { ImGui::SameLine(); if (dugme("Durdur", "dur")) cal("", 0); }     // altyazı kipinde çalınabilen tek şey İngilizcesi
    // 0.7: dublaj kipinde Türkçe çalmayan replik ALTYAZI gibi değerlendirilir (metin + kelime sürüm 0), üstüne "Dublaj" kartı gelir.
    // Altyazı hiç çevrilmemişse (Türkçesi boş) oyunda İngilizcesi görünür: kelime işareti o metne konur.
    bool yok = eksik_satiri(s), metin0 = alt || yok;
    const Surum* v = metin0 ? nullptr : surum_bul(s, g_surum);
    bool var = metin0 || v; int no = v ? v->no : 0; // var: kelime işareti yazılabilir mi; no: yazılacağı sürüm (altyazı değerlendirmesinde 0)
    // ── metin: kelimeye basınca, SEÇİLİ karttaki (mavi) sesin (altyazı kipinde altyazının) sorunlu kelimesi olarak işaretlenir ──
    static const std::string BOS;                   // oyunda altyazısı yoksa sürüm 0'a kelime işareti konmaz (metin yalnız döküm)
    const std::string& m = metin0 && altyazi_yok(s) ? BOS : v && !v->metin.empty() ? v->metin : (metin0 && s.tr.empty()) ? s.en : s.tr; Rapor r; if (var) r = g_rapor[anahtar(s.ses, no)];
    if (s.video && m.empty()) soluk("Oyunun videosu: %s. Videonun altyazısı yok; ne duyduğunu aşağıya yazabilirsin.", s.ses.c_str() + 6);
    else if (m.empty() && altyazi_yok(s)) soluk("Bu sesin altyazısı yok.");
    else if (metin0 && s.tr.empty()) soluk("Altyazısı Türkçeye çevrilmemiş (oyunda İngilizce görünür). Hatalı kelimeye bas (isteğe bağlı):");
    else if (metin0) soluk("Yanlış ya da hatalı yazılmış kelimeye bas, kırmızı olsun (isteğe bağlı):");
    else if (v) soluk("Yanlış okunan kelimeye bas, kırmızı olsun (isteğe bağlı):");
    float sag = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x, bosluk = ImGui::CalcTextSize(" ").x; int k = 0;
    for (auto& w : bol(m, ' ')) {
        if (w.empty()) continue;
        ImVec2 b = ImGui::CalcTextSize(w.c_str());
        if (k) { ImGui::SameLine(0, bosluk); if (ImGui::GetCursorScreenPos().x + b.x > sag) ImGui::NewLine(); }
        std::string an = std::to_string(k) + ":" + w; ImGui::PushID(k);
        ImVec2 p = ImGui::GetCursorScreenPos(); bool bas = ImGui::InvisibleButton("k", b), ust = ImGui::IsItemHovered(); iz("kelime:" + std::to_string(k)); k++;
        for (char& c : an) if (c == '|' || c == '\t') c = '/';
        bool isaret = r.kelime.count(an) != 0;
        if (bas && var) { if (isaret) r.kelime.erase(an); else r.kelime.insert(an); rapor_kaydet(s.ses, no, r); }
        auto* c = ImGui::GetWindowDrawList(); c->AddText(p, ImGui::GetColorU32(isaret ? KIRMIZI : BEYAZ), w.c_str());
        if (isaret || (ust && var)) c->AddLine(ImVec2(p.x, p.y + b.y), ImVec2(p.x + b.x, p.y + b.y), ImGui::GetColorU32(isaret ? KIRMIZI : SOLUK), 2);
        ImGui::PopID();
    }
    if (v && v->engel == "eski_metin") soluk("Altyazı artık şöyle: %s", s.tr.c_str());
    if (&m == &BOS) { if (!s.en.empty()) soluk("Sesin metni (oyunda altyazı olarak görünmez): %s", s.en.c_str()); }
    else if (&m != &s.en) soluk("%s", s.en.c_str());     // çevrilmemiş altyazıda İngilizcesi zaten yukarıda
    if (yok) { eksik_karti(s); altyazi_karti(s); }  // 0.7: Türkçe çalmayan replik / video / altyazısız: "Dublaj" (eksik) + "Altyazı" kartı
    if (alt) { if (!yok) altyazi_karti(s); return; }
    // ── toplulukta tek kart: oyunda duyduğu sürüm ──
    if (v) ses_karti(s, v, 1);
}
static void gonderim_satiri(); static void gonder_dugmesi(); static void isim_satiri(); static bool alt_sigar(const char* yazi);   // aşağıda (6c)
static void ciz() {
    ImVec2 e = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos(ImVec2(e.x * 0.06f, e.y * 0.06f), ImGuiCond_Once); ImGui::SetNextWindowSize(ImVec2(e.x * 0.88f, e.y * 0.86f), ImGuiCond_Once);
    ImGui::SetNextWindowSizeConstraints(ImVec2(std::min(420.f, e.x * 0.9f), std::min(300.f, e.y * 0.9f)), ImVec2(e.x * 0.98f, e.y * 0.96f));
    bool acik = true;
    // başlık kipe göre; "###panel": yazı değişse de pencerenin kimliği (yeri, boyutu) aynı kalır
    const char* baslik = gorunum_altyazi() ? "Türkçe altyazı geri bildirimi  (Esc: menüye dön)###panel"
                                           : "Türkçe dublaj geri bildirimi  (Esc: menüye dön)###panel";
    if (ImGui::Begin(baslik, &acik, ImGuiWindowFlags_NoCollapse)) {
        {   // ekranın dışına taşan paneli içeri çek (boyut yukarıda sınırlandı)
            ImVec2 wp = ImGui::GetWindowPos(), ws = ImGui::GetWindowSize();
            ImVec2 np(std::min(std::max(wp.x, 0.f), std::max(0.f, e.x - ws.x)), std::min(std::max(wp.y, 0.f), std::max(0.f, e.y - ws.y)));
            if (np.x != wp.x || np.y != wp.y) ImGui::SetWindowPos(np);
        }
        AcquireSRWLockShared(&g_vk);
        float alt = ImGui::GetFrameHeightWithSpacing() + 6;
        ImGui::BeginChild("sol", ImVec2(ImGui::GetContentRegionAvail().x * 0.38f, -alt), ImGuiChildFlags_Borders);
        if (ImGui::BeginTabBar("t")) {
            if (ImGui::BeginTabItem("Duyduğun replikler")) {
                ImGui::Checkbox("yalnız işaretlediklerim", &g_yalniz_isaret); iz("yalniz_isaret");
                ImGui::BeginChild("l");
                AcquireSRWLockShared(&g_ck); auto son = g_calan; ReleaseSRWLockShared(&g_ck);
                ULONGLONG su = GetTickCount64(); int k = 0;
                for (auto& c : son) {
                    auto i = g_dizin.find(kucuk(c.ses)); char on[40]; unsigned sn = (unsigned)((su - c.an) / 1000);
                    if (sn < 60) sprintf(on, "%u sn", sn); else sprintf(on, "%u dk", sn / 60);
                    if (i == g_dizin.end()) {
                        if (g_sozsuz.count(kucuk(c.ses))) continue;      // içinde söz yok: listede gösterilmez
                        if (!c.ses.empty() && c.ses[0] == '#') ImGui::TextColored(SARI, "%s  %s", on, c.ses.c_str() + 1);   // tespit (Türkçe değil / kesildi / video)
                        else if (!g_yalniz_tr) soluk("%s  %s (listede yok%s%s)", on, c.ses.c_str(), _strnicmp(c.ses.c_str(), "vo_", 3) ? "" : ", İngilizce çalar", eksik_mi(c.ses) ? ", dublajı eksik bildirildi" : "");
                        continue;
                    }
                    const Satir& s = g_satir[i->second]; bool alt = altyazi_kipi(c.tr); if (!alt && g_yalniz_tr && !oyundaki(s)) continue;
                    if (g_yalniz_isaret) {      // 0.7: eksik dublaj ve Türkçe çalmayanın altyazı işareti (sürüm 0) de "işaretlediklerim"
                        auto q = g_rapor.find(anahtar(s.ses, alt ? 0 : oyundaki(s) ? oyundaki(s) : etkin_surum(s))), q0 = g_rapor.find(anahtar(s.ses, 0));
                        bool yk = eksik_satiri(s);
                        bool isa = (q != g_rapor.end() && q->second.sorunlu()) || (yk && eksik_mi(s.ses)) || (yk && q0 != g_rapor.end() && q0->second.sorunlu());
                        if (!isa) continue;
                    }
                    if (g_secili.empty() || g_son_sec) { sec(s); g_son_sec = false; }
                    satir_goster(s, on, k++);
                }
                if (son.empty()) soluk("Henüz replik çalmadı.");
                ImGui::EndChild(); ImGui::EndTabItem();
            }
            // Toplulukta üstte spoiler uyarısı: oyuncu henüz duymadığı replikleri de görür.
            bool tum = ImGui::BeginTabItem("Bütün replikler"); iz("tum");
            if (tum) {
                ImGui::TextColored(SARI, "Dikkat: henüz duymadığın replikler de burada, sonrasının sürprizini bozabilir.");
                ImGui::SetNextItemWidth(-1); yazi_alani("##ara", "ara: kişi, kelime ya da ses adı", g_ara, sizeof g_ara); iz("ara");
                ImGui::BeginChild("l2");
                static std::vector<int> bulunan; static std::string onceki = "\x01"; static size_t adet = 0; std::string a = kucuk(g_ara);
                if (a != onceki || adet != g_satir.size()) {
                    onceki = a; adet = g_satir.size(); bulunan.clear();
                    // altyazısız konuşmalar (0.7, metinsiz satır, ~3.000) ancak aranınca (ses adıyla) listelenir: boş listeyi doldurmasın
                    for (int i = 0; i < (int)adet; i++) { auto& s = g_satir[i]; if (a.empty() ? !altyazisiz(s) : kucuk(s.ses + " " + s.konusan + " " + s.tr + " " + s.en).find(a) != std::string::npos) bulunan.push_back(i); }
                }
                soluk("%d replik", (int)bulunan.size());
                ImGuiListClipper c; c.Begin((int)bulunan.size());
                while (c.Step()) for (int i = c.DisplayStart; i < c.DisplayEnd; i++) satir_goster(g_satir[bulunan[i]], "", 10000 + i);
                ImGui::EndChild(); ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
        ImGui::EndChild(); ImGui::SameLine();
        ImGui::BeginChild("sag", ImVec2(0, -alt), ImGuiChildFlags_Borders);
        auto i = g_dizin.find(kucuk(g_secili));
        if (i != g_dizin.end()) ayrinti(g_satir[i->second]); else soluk("Soldan bir replik seç.");
        ImGui::EndChild();
        isim_satiri();                              // alt satırın EN BAŞI: isim · Hepsini gönder · durum · bekleyen
        gonder_dugmesi();                           // YAZILARDAN ÖNCE
        if (g_caliyor && (g_cal_banka ? (g_fsb_caliyor != 0 || GetTickCount64() - g_cal_an < 800) : GetTickCount64() < g_caliyor_bitis)) ImGui::TextColored(YESIL, "Çalıyor");
        else if (!g_durum.empty()) { size_t n = g_durum.size(); std::string d = g_durum; while (n > 8 && !alt_sigar(d.c_str())) d = kisalt(g_durum, n -= 4); soluk("%s", d.c_str()); }
        else if (alt_sigar("Kararlar hemen kaydedilir. Esc: oyunun menüsüne dön.")) soluk("Kararlar hemen kaydedilir. Esc: oyunun menüsüne dön.");
        else soluk("Esc: menüye dön");
        gonderim_satiri();                          // adres varsa: bekleyen / gönderilen
        ReleaseSRWLockShared(&g_vk);
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) && !ImGui::IsAnyItemActive()) acik = false;   // Esc: panel kapanır, oyunun menüsüne dönülür
    ImGui::End();
    if (!acik) ac_kapat();
}

// ── 7) EKRANA ÇİZİM (D3D11 Present) ───────────────────────────────────────────────────────────────────────────
typedef HRESULT (__stdcall *FnPresent)(IDXGISwapChain*, UINT, UINT);
typedef HRESULT (__stdcall *FnPresent1)(IDXGISwapChain1*, UINT, UINT, const DXGI_PRESENT_PARAMETERS*);
typedef HRESULT (__stdcall *FnBoyut)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);
typedef HRESULT (__stdcall *FnZincir)(void*, IUnknown*, DXGI_SWAP_CHAIN_DESC*, IDXGISwapChain**);
typedef HRESULT (__stdcall *FnZincir2)(void*, IUnknown*, HWND, const DXGI_SWAP_CHAIN_DESC1*, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC*, IDXGIOutput*, IDXGISwapChain1**);
static FnPresent a_present; static FnPresent1 a_present1; static FnBoyut a_boyut; static FnZincir a_zincir; static FnZincir2 a_zincir2;
static ID3D11Device* g_d; static ID3D11DeviceContext* g_c; static ID3D11RenderTargetView* g_rtv; static IDXGISwapChain* g_sc;
static UINT g_en, g_boy; static bool g_bozuk = false; static LARGE_INTEGER g_son, g_frek;
static struct { bool var; float x, y; bool bas; } g_sf;   // sınama faresi

static bool hazirla(IDXGISwapChain* s) {
    if (g_sc && g_sc != s) {                        // oyun ekranı yeniden kurdu
        gunluk("yeni swapchain"); ImGui_ImplDX11_Shutdown(); ImGui::DestroyContext();
        if (g_rtv) g_rtv->Release(); g_rtv = nullptr; g_c->Release(); g_d->Release(); g_sc = nullptr;
    }
    if (!g_sc) {
        DXGI_SWAP_CHAIN_DESC d;
        if (FAILED(s->GetDesc(&d)) || FAILED(s->GetDevice(__uuidof(ID3D11Device), (void**)&g_d))) return false;
        g_d->GetImmediateContext(&g_c); g_sc = s;
        if (g_pencere != d.OutputWindow) {
            g_pencere = d.OutputWindow; g_unicode = IsWindowUnicode(g_pencere) != 0;
            a_wp = (WNDPROC)(g_unicode ? GetWindowLongW(g_pencere, GWL_WNDPROC) : GetWindowLongA(g_pencere, GWL_WNDPROC));   // önce asıl adres: ileti araya girebilir
            if (g_unicode) SetWindowLongW(g_pencere, GWL_WNDPROC, (LONG)k_wp); else SetWindowLongA(g_pencere, GWL_WNDPROC, (LONG)k_wp);
        }
        ImGui::CreateContext(); ImGuiIO& io = ImGui::GetIO(); io.IniFilename = nullptr; io.LogFilename = nullptr; ImGui::StyleColorsDark();
        ImGuiStyle& t = ImGui::GetStyle(); t.Colors[ImGuiCol_WindowBg] = ImVec4(0.07f, 0.08f, 0.10f, 0.96f);
        t.WindowRounding = 6; t.FrameRounding = 4; t.FramePadding = ImVec2(9, 5); t.ItemSpacing = ImVec2(8, 7);
        float px = std::max(16.f, d.BufferDesc.Height / 1080.f * 20.f);
        static const ImWchar H[] = {0x20, 0xFF, 0x100, 0x17F, 0x2010, 0x2027, 0x2030, 0x203A, 0};
        if (!io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", px, nullptr, H)) io.Fonts->AddFontDefault();
        ImGui_ImplDX11_Init(g_d, g_c); QueryPerformanceFrequency(&g_frek); QueryPerformanceCounter(&g_son);
        gunluk("cizim hazir: %ux%u bicim %d unicode %d", d.BufferDesc.Width, d.BufferDesc.Height, d.BufferDesc.Format, g_unicode);
    }
    if (!g_rtv) {
        ID3D11Texture2D* b = nullptr; if (FAILED(s->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&b))) return false;
        D3D11_TEXTURE2D_DESC d; b->GetDesc(&d); g_en = d.Width; g_boy = d.Height;
        HRESULT h = g_d->CreateRenderTargetView(b, nullptr, &g_rtv); b->Release(); if (FAILED(h)) return false;
    }
    return true;
}
static ImGuiKey tus(int v) {
    switch (v) {
        case VK_BACK: return ImGuiKey_Backspace; case VK_DELETE: return ImGuiKey_Delete; case VK_LEFT: return ImGuiKey_LeftArrow;
        case VK_RIGHT: return ImGuiKey_RightArrow; case VK_HOME: return ImGuiKey_Home; case VK_END: return ImGuiKey_End;
        case VK_RETURN: return ImGuiKey_Enter; case VK_ESCAPE: return ImGuiKey_Escape;
    }
    return ImGuiKey_None;
}
// BASILI KALAN TUŞ: paneli kapatan Esc'nin BIRAKILIŞI oyuna gider → ImGui Esc'yi basılı sanır, sonraki açılışta yazı
// kutusu bunu "vazgeç" diye okuyup kendini kapatır. Alt+Tab'la giderken basılı kalan Backspace de notu siler (oyun
// arkadayken çizim durur, odak kaybı buradan görülemez). Çare: basılı sanılan tuş klavyeye sorulur, basılı değilse
// bırakılır.
static volatile LONG g_sina_tus = 0;                // yalnız sınama (orada tuşa gerçekten basılmaz): 0 = sorma, 1 = klavyede basılı tuş yok
static void takili_tuslari_birak(ImGuiIO& io) {
    if (g_sina && !g_sina_tus) return;
    for (int v : {VK_BACK, VK_DELETE, VK_LEFT, VK_RIGHT, VK_HOME, VK_END, VK_RETURN, VK_ESCAPE})
        if (ImGui::IsKeyDown(tus(v)) && (g_sina || !(a_gaks(v) & 0x8000))) io.AddKeyEvent(tus(v), false);
}
static void girisi_ver() {                          // fare konumu/düğmesi doğrudan Windows'tan; tekerlek ve yazı k_wp kuyruğundan
    ImGuiIO& io = ImGui::GetIO(); RECT r{}; POINT p{}; GetClientRect(g_pencere, &r); a_gcp(&p); ScreenToClient(g_pencere, &p);
    takili_tuslari_birak(io);                       // fareden önce: ImGui fare düğmesi değişen karede tuşu sonraki kareye bırakır
    if (g_sf.var) { io.AddMousePosEvent(g_sf.x, g_sf.y); io.AddMouseButtonEvent(0, g_sf.bas); }
    else if (!g_sina && r.right && r.bottom) {
        bool on = GetForegroundWindow() == g_pencere;
        io.AddMousePosEvent((float)p.x * g_en / r.right, (float)p.y * g_boy / r.bottom);
        io.AddMouseButtonEvent(0, on && (a_gaks(VK_LBUTTON) & 0x8000) != 0);
    }
    std::vector<Olay> o; AcquireSRWLockExclusive(&g_ok); o.swap(g_olay); ReleaseSRWLockExclusive(&g_ok);
    for (auto& x : o) {
        if (x.tur == 1) io.AddMouseWheelEvent(0, x.a);
        else if (x.tur == 2) io.AddInputCharacterUTF16(x.h);
        else if (ImGuiKey k = tus(x.tus)) io.AddKeyEvent(k, x.bas);
    }
}
// ROZET: pencere kapalıyken sol üstte küçük yazı. Modülün çalıştığı görünsün + son 8 sn içinde çalan repliğin kim
// olduğu ve Türkçe olup olmadığı.
static ULONGLONG g_ilk_kare = 0;
static void rozet() {
    // Oyun açılınca ilk 30 sn (yayın yapan oyuncunun ekranında sürekli yazı durmasın).
    if (g_kip == KIP_KAPALI || GetTickCount64() - g_ilk_kare > 30000) return;     // kapalı kipte mod görünmez
    // Tuş adları klavye tuşu gibi sarı kutuda, yazı beyaz
    auto* c = ImGui::GetForegroundDrawList(); float p = ImGui::GetFontSize() * 0.4f, px = p * 0.9f, py = p * 0.25f;
    struct Parca { std::string t; bool tus; };
    const Parca parca[] = {{gorunum_altyazi() ? "Türkçe altyazı geri bildirimi:   hatalı altyazıyı işaretle " : "Türkçe dublaj geri bildirimi:   bozuk ya da Türkçe olmayan sesi işaretle ", false}, {g_tus_adi, true}, {"     liste: ", false}, {"Esc", true}, {" menüsünde", false}};
    float gen = 0; for (auto& q : parca) gen += ImGui::CalcTextSize(q.t.c_str()).x + (q.tus ? px * 2 : 0);
    float h = ImGui::GetTextLineHeight(); ImVec2 k(p * 2, p * 2);
    c->AddRectFilled(k, ImVec2(k.x + gen + p * 2, k.y + h + p * 1.6f), IM_COL32(10, 12, 16, 200), 5);
    float x = k.x + p, y = k.y + p * 0.8f;
    for (auto& q : parca) {
        float w = ImGui::CalcTextSize(q.t.c_str()).x;
        if (q.tus) { c->AddRectFilled(ImVec2(x, y - py), ImVec2(x + w + px * 2, y + h + py), IM_COL32(240, 176, 60, 255), p * 0.7f);
                     c->AddText(ImVec2(x + px, y), IM_COL32(20, 20, 24, 255), q.t.c_str()); x += w + px * 2; }
        else { c->AddText(ImVec2(x, y), IM_COL32(235, 235, 235, 235), q.t.c_str()); x += w; }
    }
}
// Oyunun son karesini (bizim yazılarımız çizilmeden ÖNCE) 640 genişliğe kutu ortalamasıyla küçült → yazıcı iş
// parçacığına ver. Tab (ini: isaret_tusu=) → o an çalan ya da son 5 sn içinde biten replik "sorunlu" işaretlenir. Oyun
// durmaz, menü açılmaz. Aynı repliğe 3 sn içinde tekrar basmak işareti geri alır (yanlış basma). Altyazının üstünde 3
// sn kırmızı X + replik metni. KİP: dublajda işaretlenen SES (oyunda çalan sürüm), altyazıda ALTYAZI METNİ (sürüm 0);
// kapalıda tuş hiçbir şey yapmaz.
struct IsaretBildirim { std::string ses, baslik, metin; bool kaldirildi = false; ULONGLONG an = 0; };
static IsaretBildirim g_ib;                          // son işaret bildirimi (yalnız çizim iş parçacığı)
static bool kanal_caliyor_mu(void* ch) {
    if (!ch || !f_caliyor) return false;
    __try { bool c = false; return f_caliyor(ch, &c) == 0 && c; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
// İŞARETLENECEK SES, en yeniden eskiye: 1) çalan ya da az önce (TEPKI_MS içinde) biten; 2) yoksa son 5 sn içinde biten. Böylece uzun kayıt
// çalarken 2-5 sn önce bitmiş kısa bir söz kaydın yerine geçmez, ama yeni bitmiş söze hemen basan oyuncu onu işaretler.
// İçinde söz olmayan ses (g_sozsuz) ve altyazı kipinde altyazısı olmayan Türkçe ses (hukumsuz) hiç aday olmaz.
static const ULONGLONG TEPKI_MS = 1500;
static Calan isaret_adayi(ULONGLONG su) {
    std::vector<Calan> aday;
    AcquireSRWLockShared(&g_ck);
    for (auto& x : g_calan) if (x.ses.empty() || x.ses[0] != '#') {
        aday.push_back(x);
    }
    ReleaseSRWLockShared(&g_ck);
    AcquireSRWLockShared(&g_vk);
    aday.erase(std::remove_if(aday.begin(), aday.end(), [](const Calan& c) { return g_sozsuz.count(kucuk(c.ses)) != 0; }), aday.end());
    std::vector<char> hs; for (auto& c : aday) { auto i = g_dizin.find(kucuk(c.ses)); hs.push_back(i != g_dizin.end() && hukumsuz(g_satir[i->second], c.tr)); }
    ReleaseSRWLockShared(&g_vk);
    bool hukumsuz_taze = false; size_t n = 0;
    for (auto& c : aday) {
        bool hk = hs[n++] != 0, caliyor = c.kanal && kanal_caliyor_mu(c.kanal);
        if (f_caliyor && c.kanal && !caliyor && !c.bitti) { kanal_ayir(c.kanal, c.an); c.kapat(su, false); }   // kesilmiş, bu ana dek görülmemiş
        bool suruyor = caliyor || ((!c.kanal || !f_caliyor) && !c.bitti && su <= c.bitis());   // video / isPlaying yoksa: boyu içinde
        if (!suruyor && su > c.bitis() + TEPKI_MS) continue;
        if (hk) hukumsuz_taze = true; else if (suruyor || !hukumsuz_taze) return c;
    }
    if (hukumsuz_taze) return {};                   // oyuncu altyazısı olmayan bu sese bastı: birkaç saniye önceki replik onun yerine işaretlenmesin
    const Calan* son = nullptr;                     // en son BİTEN (en son başlayan değil); o da altyazısızsa işaretlenecek bir şey yok
    for (auto& c : aday) if (su <= c.bitis() + 5000 && (!son || c.bitis() > son->bitis())) son = &c;
    return son && !hs[son - &aday[0]] ? *son : Calan{};
}
static void isaretle() {
    if (g_kip == KIP_KAPALI) return;
    ULONGLONG su = GetTickCount64(); IsaretBildirim b; b.an = su;
    Calan c = isaret_adayi(su);
    std::string ses, metin; int v = 0; bool bulundu = false, alt = altyazi_kipi(c.tr), metinsiz = false;
    if (!c.ses.empty()) {
        AcquireSRWLockShared(&g_vk); auto i = g_dizin.find(kucuk(c.ses));
        if (i != g_dizin.end()) { const Satir& s = g_satir[i->second]; v = oyundaki(s); ses = s.ses; metin = s.tr.empty() ? s.en : s.tr; bulundu = true; metinsiz = metinsiz_eksik(s, c.tr); }
        ReleaseSRWLockShared(&g_vk);
    }
    // Listede olmayan KONUŞMA (vo_) da her kipte bildirilebilir (altyazısı da yok): adıyla "eksik" yazılır, metni yok.
    if (!bulundu && !c.ses.empty() && (!_strnicmp(c.ses.c_str(), "vo_", 3) || !_strnicmp(c.ses.c_str(), "video_", 6))) { ses = c.ses; bulundu = true; c.tr = 0; metinsiz = true; }
    if (!bulundu) { b.baslik = g_kip == KIP_ALTYAZI ? "Şu an işaretlenecek altyazı yok" : "Şu an işaretlenecek replik yok"; g_ib = b; gunluk("isaret: replik yok"); return; }
    // ALTYAZI: değerlendirilen metin → sürüm 0, sesin Türkçe olup olmadığına bakılmaz. DUBLAJ: Türkçesi çalmayan replik
    // (Türkçe bankadan gelmedi ya da kurulu sürümü yok) SES işareti almaz (sürümsüz olurdu, hiçbir kartta görünmez) ama
    // YOK SAYILMAZ: "dublajı eksik" diye işaretlenir (kayıt eksik, sürüm 0). Altyazısındaki hata panelden sürüm 0 ile
    // bildirilir.
    if (alt && !metinsiz) v = 0;
    else if (metinsiz || !c.tr || !v) {
        bool vardi = eksik_mi(ses);
        bool geri = vardi && g_ib.ses == ses && !g_ib.kaldirildi && su - g_ib.an < 3000;
        b.ses = ses; b.metin = metin.empty() ? ses : metin;
        if (vardi && !geri) { b.baslik = "Zaten dublajı eksik diye işaretli  (" + g_tus_adi + ": geri al)"; g_ib = b; return; }
        if (!karar_yaz(ses, geri ? "eksik_geri" : "eksik", 0)) { b.baslik = "KAYDEDİLEMEDİ"; g_ib = b; return; }
        b.kaldirildi = geri; b.baslik = geri ? "Eksik dublaj işareti kaldırıldı" : "Türkçe değil: dublajı eksik diye işaretlendi  (" + g_tus_adi + ": geri al)";
        g_ib = b; gunluk("eksik%s: %s%s", geri ? " geri" : "", ses.c_str(), c.tr ? "" : " (Turkce bankadan calmadi)"); return;
    }
    bool vardi = g_rapor[anahtar(ses, v)].isaret;
    bool geri = vardi && g_ib.ses == ses && !g_ib.kaldirildi && su - g_ib.an < 3000;
    b.ses = ses; b.metin = metin;
    if (vardi && !geri) { g_oto_isaret.erase(anahtar(ses, v));     // oyuncu Tab'la onayladı: × artık onun, etiket geri alınınca kalkmaz
        b.baslik = "Zaten işaretli  (" + g_tus_adi + ": geri al)"; g_ib = b; return; }
    if (!(geri ? isaret_kaldir(ses, v, g_rapor[anahtar(ses, v)]) : karar_yaz(ses, "isaret", v))) { b.baslik = "KAYDEDİLEMEDİ"; g_ib = b; return; }
    b.kaldirildi = geri; b.baslik = geri ? "İşaret kaldırıldı" : std::string(alt ? "Altyazı sorunlu" : "Sorunlu") + " olarak işaretlendi  (" + g_tus_adi + ": geri al)";
    g_ib = b; gunluk("isaret%s: %s %s v%03d", geri ? " geri" : "", ses.c_str(), alt ? "altyazi" : "ses", v);
}
static void isaret_ciz() {                          // altyazının biraz üstü, ortada
    ULONGLONG su = GetTickCount64(); if (g_kip == KIP_KAPALI || !g_ib.an || su - g_ib.an > 3000) return;
    ImVec2 e = ImGui::GetIO().DisplaySize; auto* c = ImGui::GetForegroundDrawList(); ImFont* f = ImGui::GetFont();
    float yb = ImGui::GetFontSize() * 1.1f, p = ImGui::GetFontSize() * 0.6f, x = yb * 1.1f;      // x: çarpı işaretinin boyu
    std::string m = g_ib.metin.empty() ? "" : "\"" + kisalt(g_ib.metin, 90) + "\"";
    ImVec2 b1 = f->CalcTextSizeA(yb, FLT_MAX, 0, g_ib.baslik.c_str()), b2 = m.empty() ? ImVec2(0, 0) : f->CalcTextSizeA(yb * 0.85f, FLT_MAX, 0, m.c_str());
    float g = std::max(b1.x, b2.x) + x + p, h = b1.y + (m.empty() ? 0 : b2.y + 4);
    ImVec2 k((e.x - g) / 2, e.y * 0.72f - h);
    c->AddRectFilled(ImVec2(k.x - p, k.y - p), ImVec2(k.x + g + p, k.y + h + p), IM_COL32(10, 12, 16, 215), 6);
    ImU32 renk = g_ib.kaldirildi || g_ib.ses.empty() ? IM_COL32(170, 170, 175, 255) : IM_COL32(250, 115, 107, 255);
    ImVec2 o(k.x + x / 2, k.y + h / 2); float y = x * 0.38f;                                       // kendimiz çizeriz: yazı tipinden bağımsız
    c->AddLine(ImVec2(o.x - y, o.y - y), ImVec2(o.x + y, o.y + y), renk, x * 0.16f); c->AddLine(ImVec2(o.x - y, o.y + y), ImVec2(o.x + y, o.y - y), renk, x * 0.16f);
    c->AddText(f, yb, ImVec2(k.x + x + p, k.y), renk, g_ib.baslik.c_str());
    if (!m.empty()) c->AddText(f, yb * 0.85f, ImVec2(k.x + x + p, k.y + b1.y + 4), IM_COL32(235, 235, 235, 255), m.c_str());
}
static int tus_coz(std::string a) {                 // ini'deki tuş adı → Windows tuş kodu
    for (char& ch : a) if (ch >= 'a' && ch <= 'z') ch -= 32;
    struct { const char* ad; int vk; } T[] = {{"TAB", VK_TAB}, {"CAPSLOCK", VK_CAPITAL}, {"CAPS", VK_CAPITAL}, {"`", VK_OEM_3}, {"TILDE", VK_OEM_3},
        {"INSERT", VK_INSERT}, {"HOME", VK_HOME}, {"DELETE", VK_DELETE}, {"PAGEUP", VK_PRIOR}, {"PAGEDOWN", VK_NEXT}, {"BACKSPACE", VK_BACK},
        {"MOUSE4", VK_XBUTTON1}, {"MOUSE5", VK_XBUTTON2}, {"NUMPAD0", VK_NUMPAD0}, {"NUMPAD5", VK_NUMPAD5}, {"RCTRL", VK_RCONTROL}, {"RALT", VK_RMENU}};
    for (auto& t : T) if (a == t.ad) return t.vk;
    if (a.size() == 1 && ((a[0] >= 'A' && a[0] <= 'Z') || (a[0] >= '0' && a[0] <= '9'))) return a[0];
    if (a.size() >= 2 && a[0] == 'F' && atoi(a.c_str() + 1) >= 1 && atoi(a.c_str() + 1) <= 12) return VK_F1 + atoi(a.c_str() + 1) - 1;
    if (a.size() > 2 && a[0] == '0' && a[1] == 'X') return (int)strtol(a.c_str() + 2, nullptr, 16);
    return 0;
}

// ini: gonder=<adres>. Adres yoksa HİÇBİR ŞEY gönderilmez. kararlar.tsv yalnız eklenir → gönderim = "nereye kadar
// gönderildi" sayacı (gonderildi.txt, bayt). Bir satır ancak BEKLEME kadar eskiyince gider (savaşta yanlış işareti
// panelden kaldırma fırsatı); "Şimdi gönder" beklemeyi atlar. Giden: oyuncu numarası (rastgele, oyuncu.txt), mod
// sürümü, paket sürümü + işaret/rapor satırları; oyuncu KENDİ yazdıysa isim (0.8). Hesap adı, makine bilgisi YOK. İSİM:
// ayrıntılı panelin üstündeki hane. Yeri oyuncu.txt'nin yanında isim.txt; boşsa dosya da başlık satırı da yok. Çizim iş
// parçacığı yazar, yardımcı saklar + yollar.
static SRWLOCK g_isim_k = SRWLOCK_INIT; static std::string g_ad; static volatile LONG g_ad_kirli = 0; static const size_t AD_BAYT = 48;
static std::string ad_temiz(const std::string& ham) { // sekme / satır sonu / denetim karakteri → boşluk (başlık satırı bozulmasın), baş ve son boşluk atılır, harf ortasından kesilmez
    std::string h = ham.substr(0, 512);             // isim kısa; bozuk dev dosya belleği doldurmasın
    if (ham.size() > 512) while (!h.empty() && ((unsigned char)ham[h.size()] & 0xC0) == 0x80) h.pop_back();
    // elle ANSI kaydedilmiş isim.txt: geçersiz UTF-8 sunucuya gitmesin, Windows kod sayfasından çevrilir
    if (!h.empty() && !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, h.data(), (int)h.size(), nullptr, 0)) {
        std::wstring w(h.size(), 0); w.resize(MultiByteToWideChar(CP_ACP, 0, h.data(), (int)h.size(), &w[0], (int)w.size()));
        h.resize(w.size() * 3); h.resize(WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &h[0], (int)h.size(), nullptr, nullptr));
    }
    std::string o; for (char ch : h) { char c = (unsigned char)ch < 0x20 || ch == 0x7F ? ' ' : ch; if (c != ' ' || (!o.empty() && o.back() != ' ')) o += c; }
    size_t n = AD_BAYT; if (o.size() > n) { while (n && ((unsigned char)o[n] & 0xC0) == 0x80) n--; o.resize(n); }
    while (!o.empty() && o.back() == ' ') o.pop_back(); return o;
}
static std::wstring g_adres; static std::string g_oyuncu, g_paket = "?"; static const int BEKLEME_SN = 600;
static volatile LONG g_bekleyen = 0, g_gonderilen = 0, g_gonder_hata = 0;
static volatile LONG g_gonder_istek = 0, g_gonder_biten = 0;   // "Gönder"e her basış bir numara alır · biten: sonucu belli olan son basış (menü kendi numarası bitince sonucu yazar)
static volatile LONG g_gonder_boy = 0;              // son basış ANINDA karar dosyasının boyu: yalnız ondan önceki satırlar 10 dakikayı beklemez
static LONG g_gonder_no = 0; static ULONGLONG g_menu_bilgi_bitis = 0;      // menüdeki "Gönder": basışın numarası (0 = bekleyen sonuç yok) · yazının görüneceği son an. Yalnız çizim iş parçacığı kullanır
static void menu_sonucu_dusur() { g_gonder_no = 0; g_menu_bilgi_bitis = 0; }
static void gonder_iste() {                         // çizim iş parçacığı: karar dosyasındaki her şey beklemeden gitsin
    WIN32_FILE_ATTRIBUTE_DATA a{}; if (!GetFileAttributesExW((g_veri + L"kararlar.tsv").c_str(), GetFileExInfoStandard, &a)) a.nFileSizeLow = 0;
    InterlockedExchange(&g_gonder_boy, (LONG)a.nFileSizeLow); InterlockedIncrement(&g_gonder_istek); SetEvent(g_cal_olay);
}
static void gonderildi_yaz(const std::string& deger) {
    const std::wstring g = g_veri + L"gonderildi.tmp"; if (!DeleteFileW(g.c_str()) && GetLastError() != ERROR_FILE_NOT_FOUND) return;      // eski geçici dosya silinemedi: sonuna eklenmesin
    if (ekle(L"gonderildi.tmp", deger)) MoveFileExW(g.c_str(), (g_veri + L"gonderildi.txt").c_str(), MOVEFILE_REPLACE_EXISTING);      // yazılamadıysa (disk dolu) eldeki yer korunur; sonraki geçiş yeniden dener
}
struct GonderSonuc { LONG gitti, alinan, red, bekleyen; bool hata; ULONGLONG an; };      // an: geçişin bittiği an
static GonderSonuc g_sonuc; static SRWLOCK g_sonuc_k = SRWLOCK_INIT;     // son "Gönder" geçişinin (bütün parçalar) özeti; kendiliğinden başlayan geçişler buna dokunmaz
static ULONGLONG zaman_sn(const std::string& d) {   // "YYYY-MM-DD HH:MM:SS" (yerel) → saniye
    SYSTEMTIME t{}; if (sscanf(d.c_str(), "%hu-%hu-%hu %hu:%hu:%hu", &t.wYear, &t.wMonth, &t.wDay, &t.wHour, &t.wMinute, &t.wSecond) != 6) return 0;
    FILETIME f; if (!SystemTimeToFileTime(&t, &f)) return 0; return (((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime) / 10000000ULL;
}
static ULONGLONG simdi_sn() { SYSTEMTIME t; GetLocalTime(&t); FILETIME f; SystemTimeToFileTime(&t, &f); return (((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime) / 10000000ULL; }
static bool post(const std::string& govde, LONG& al, LONG& red) {   // WinHTTP: https POST, text/plain. 200 ya da 302 (Apps Script yönlendirmesi) = alındı. al / red: sunucunun aldığı / reddettiği satır
    URL_COMPONENTS u{}; u.dwStructSize = sizeof u; wchar_t ana[256], yol[1024]; u.lpszHostName = ana; u.dwHostNameLength = 256; u.lpszUrlPath = yol; u.dwUrlPathLength = 1024;
    if (!WinHttpCrackUrl(g_adres.c_str(), 0, 0, &u)) return false;
    bool ok = false; HINTERNET o = WinHttpOpen(L"TurkceDublaj-GeriBildirim", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0);
    HINTERNET b = o ? WinHttpConnect(o, ana, u.nPort, 0) : nullptr;
    HINTERNET q = b ? WinHttpOpenRequest(b, L"POST", yol, nullptr, nullptr, nullptr, u.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0) : nullptr;
    if (q) {
        DWORD y = WINHTTP_OPTION_REDIRECT_POLICY_NEVER; WinHttpSetOption(q, WINHTTP_OPTION_REDIRECT_POLICY, &y, sizeof y);
        WinHttpSetTimeouts(q, 5000, 5000, 10000, 10000);
        if (WinHttpSendRequest(q, L"Content-Type: text/plain; charset=utf-8", (DWORD)-1, (void*)govde.data(), (DWORD)govde.size(), (DWORD)govde.size(), 0) && WinHttpReceiveResponse(q, nullptr)) {
            DWORD k = 0, n = sizeof k; WinHttpQueryHeaders(q, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &k, &n, nullptr);
            ok = k == 200 || k == 302; if (!ok) gunluk("gonderim: sunucu %lu dedi", k);
            if (k == 200) {                         // yanıtın içi okunur (alinan/reddedilen/nedenler)
                std::string y; DWORD var = 0;
                while (WinHttpQueryDataAvailable(q, &var) && var && y.size() < 4096) { std::string p(var, 0); DWORD o2 = 0; if (!WinHttpReadData(q, &p[0], var, &o2) || !o2) break; y.append(p.data(), o2); }
                size_t a = y.find("\"alinan\":"), r = y.find("\"reddedilen\":"), n = y.find("\"nedenler\":");
                al = a == std::string::npos ? 0 : atol(y.c_str() + a + 9); red = r == std::string::npos ? 0 : atol(y.c_str() + r + 13);
                if (red > 0) { std::string ned = n == std::string::npos ? "?" : y.substr(n + 11, std::min<size_t>(120, y.size() - n - 11)); gunluk("gonderim: sunucu %ld satir aldi, %ld satir REDDETTI %s", al, red, ned.c_str()); }
            }
        } else gunluk("gonderim: baglanti hatasi %lu", GetLastError());
        WinHttpCloseHandle(q);
    }
    if (b) WinHttpCloseHandle(b); if (o) WinHttpCloseHandle(o); return ok;
}
// PARÇA PARÇA (0.11): sunucu bir istekte en çok 300 satır / 64 KB alır, fazlasını TOPTAN reddeder (413). Bekleyenler tek pakette gidince 300'ü geçen oyuncu
// (internetsiz iki "Hepsini gönder" yeter) bir daha hiçbir şey gönderemiyordu. Her çağrıda BİR parça gider: aralarda ses düğmeleri ve yoklama işler.
// Gönderilen parça hemen gonderildi.txt'ye yazılır; kopan yerden sürer.
static const int PARCA_SATIR = 250; static const size_t PARCA_BAYT = 60000;
static void gonderim_adimi() {                      // yardımcı iş parçacığı: her 200 ms çağrılır; geçiş 60 sn'de bir (ya da "Gönder"de) başlar, bütün parçalar gidince biter
    static ULONGLONG son = 0; static size_t giden_yer = 0;   // giden_yer: bu oturumda gönderilen son yer (gonderildi.txt yazılamasa da aynı satır yeniden gitmesin)
    static struct Gecis { bool acik, devam; LONG gitti, alinan, red; } G;
    const ULONGLONG t = GetTickCount64(); const LONG istek = g_gonder_istek; const bool hemen = istek != g_gonder_biten;     // geçiş sürerken basılan "Gönder" o geçişe katılır
    struct Cikis { LONG istek; bool hemen; ~Cikis() {           // hangi satırdan çıkılırsa çıkılsın: geçiş bittiyse özet, EN SON biten basış yazılır (menü önce ona bakar). Bu çağrıdan sonra basılan "Gönder" bitmiş sayılmaz
        if (G.devam) { G.devam = false; return; }
        InterlockedExchangeAdd(&g_gonderilen, G.gitti);
        if (hemen) {
            AcquireSRWLockExclusive(&g_sonuc_k); g_sonuc = {G.gitti, G.alinan, G.red, g_bekleyen, g_gonder_hata != 0, GetTickCount64()}; ReleaseSRWLockExclusive(&g_sonuc_k);
            InterlockedExchange(&g_gonder_biten, istek);
        }
        G = Gecis{};
    } } cikis{istek, hemen};
    if (g_kip == KIP_KAPALI) return;                // kapalı kipte hiçbir şey gitmez (bekleyen satırlar kip açılınca gider)
    if (g_adres.empty() || (!G.acik && !hemen && t - son < 60000)) return;
    son = t; G.acik = true;
    std::string ic, o; auto al = [](const wchar_t* ad, std::string& i) {      // dosya yoksa boş sayılır; var ama o an okunamıyorsa (yedekleme, virüs tarayıcısı) false
        if (oku(g_veri + ad, i)) return true; i.clear(); return GetFileAttributesW((g_veri + ad).c_str()) == INVALID_FILE_ATTRIBUTES && GetLastError() == ERROR_FILE_NOT_FOUND; };
    if (!al(L"kararlar.tsv", ic) || (!al(L"gonderildi.txt", o) && !giden_yer)) { if (hemen) InterlockedExchange(&g_gonder_hata, 1); return; }   // sonra denenir ("Gönder"e basıldıysa gönderilemedi denir); yeri bilmeden baştan göndermek eski satırları yineler
    size_t dosya_yer = (size_t)_strtoui64(o.c_str(), nullptr, 10); if (dosya_yer > ic.size()) { dosya_yer = 0; gonderildi_yaz("0"); }   // karar dosyası silinmiş / küçülmüş: baştan (eski değer kalırsa yeni dosya onu aşınca baştaki satırlar atlanırdı)
    if (giden_yer > ic.size()) giden_yer = 0;
    const size_t yer = std::max(dosya_yer, giden_yer), sinir = hemen ? (size_t)g_gonder_boy : 0;
    if (yer != dosya_yer) { gonderildi_yaz(std::to_string(yer)); dosya_yer = yer; }      // geçen sefer yazılamamış: bu gönderim başarısız olsa da dosya yetişsin
    AcquireSRWLockShared(&g_isim_k); std::string ad = g_ad; ReleaseSRWLockShared(&g_isim_k);
    std::string govde = std::string("oyun\t") + OYUN + "\noyuncu\t" + g_oyuncu + "\nmod\t" + MOD_SURUM + "\npaket\t" + g_paket + (ad.empty() ? "" : "\nad\t" + ad) + "\n---\n";
    size_t bitis = yer, b = yer; LONG satir = 0, bekleyen = 0; ULONGLONG su = simdi_sn(); bool dur = false, dolu = false;   // dolu: parça doldu, arkasında gönderilecek satır var
    for (size_t n; (n = ic.find('\n', b)) != std::string::npos; b = n + 1) {
        std::string l = ic.substr(b, n - b); satir_sonu(l); auto p = bol(l, '\t'); if (p.size() < 4 || l.size() > PARCA_BAYT) { if (!dur) bitis = n + 1; continue; }   // bozuk satır atlanır
        if (p[2] != "isaret" && p[2] != "isaret_geri" && p[2] != "rapor" && p[2] != "calindi" && p[2] != "iyi" && p[2] != "eksik" && p[2] != "eksik_geri") { if (!dur) bitis = n + 1; continue; }
        if (dur || (b >= sinir && su < zaman_sn(p[0]) + BEKLEME_SN)) { dur = true; bekleyen++; continue; }   // sıra bozulmasın: ilk bekleyende dur
        if (satir && (satir >= PARCA_SATIR || govde.size() + l.size() >= PARCA_BAYT)) { dur = dolu = true; bekleyen++; continue; }
        govde += l + "\n"; bitis = n + 1; satir++;
    }
    InterlockedExchange(&g_bekleyen, bekleyen + satir);      // yoldaki satırlar da bekliyor sayılır (panelde istek sürerken "bekleyen 0, gönderilen 0" görünmesin)
    if (satir) {
        LONG al = 0, red = 0;
        if (!post(govde, al, red)) { InterlockedExchange(&g_gonder_hata, 1); return; }
        InterlockedExchange(&g_gonder_hata, 0); InterlockedExchange(&g_bekleyen, bekleyen); G.gitti += satir; G.alinan += al; G.red += red;
        gunluk("gonderildi: %ld satir%s", satir, dolu ? ", devami var" : "");
    } else if (!bekleyen) InterlockedExchange(&g_gonder_hata, 0);      // gidecek de bekleyen de yok (karar dosyası silinmiş): eski hata yazısı kalmasın
    giden_yer = bitis; if (bitis != dosya_yer) gonderildi_yaz(std::to_string(bitis));
    G.devam = dolu || g_gonder_istek != istek;      // sırada parça var ya da bu arada "Gönder"e basıldı: sonraki çağrıda sürer
}
// OYUNCU NUMARASI: rastgele, bir kez üretilir. Hesap / makine bilgisi OKUNMAZ. Yeri
// %LOCALAPPDATA%\TurkceDublaj\oyuncu.txt: modu silip yeniden kuran ya da başka oyunumuzun modunu kuran aynı numarayla
// gelir (aynı kişi iki kez sayılmaz). Klasör açılamazsa veri klasörü. Sınamada hep veri klasörü. Eski sürümün veri
// klasöründeki oyuncu.txt'si varsa o taşınır.
static std::wstring oyuncu_yolu(const wchar_t* dosya = L"oyuncu.txt") {
    wchar_t y[MAX_PATH]; DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", y, MAX_PATH);
    if (g_sina || !n || n >= MAX_PATH - 40) return g_veri + dosya;
    std::wstring k = std::wstring(y) + L"\\TurkceDublaj"; CreateDirectoryW(k.c_str(), nullptr);
    if (GetFileAttributesW(k.c_str()) == INVALID_FILE_ATTRIBUTES) return g_veri + dosya;
    return k + L"\\" + dosya;
}
static void ad_adimi() {                            // yardımcı iş parçacığı: isim değiştiyse dosyaya yaz (silindiyse dosyayı kaldır)
    if (!InterlockedExchange(&g_ad_kirli, 0)) return;
    AcquireSRWLockShared(&g_isim_k); std::string ad = g_ad; ReleaseSRWLockShared(&g_isim_k); std::wstring y = oyuncu_yolu(L"isim.txt");
    if (ad.empty()) { DeleteFileW(y.c_str()); return; }
    HANDLE f = CreateFileW(y.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(f, ad.data(), (DWORD)ad.size(), &w, nullptr); CloseHandle(f); }
}
static bool alt_sigar(const char* yazi) {           // alt satırda (düğmeden sonra) durum yazısı + gönderim yazısı yan yana sığar mı (dar pencerede kısası yazılır)
    return ImGui::GetContentRegionAvail().x > ImGui::CalcTextSize(yazi).x + ImGui::GetFontSize() * (g_adres.empty() ? 1 : 24);
}
static void isim_satiri() {                         // ayrıntılı panelin alt satırının en başı (adres varsa): isteğe bağlı isim
    if (g_adres.empty()) return;
    static char y[AD_BAYT + 1]; static bool ilk = true; if (ilk) { ilk = false; AcquireSRWLockShared(&g_isim_k); strncpy(y, g_ad.c_str(), AD_BAYT); ReleaseSRWLockShared(&g_isim_k); }
    ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("Kullanıcı:"); ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 10);
    if (yazi_alani("##isim", "isteğe bağlı", y, sizeof y)) { std::string t = ad_temiz(y); AcquireSRWLockExclusive(&g_isim_k); g_ad = t; ReleaseSRWLockExclusive(&g_isim_k); InterlockedExchange(&g_ad_kirli, 1); }
    iz("isim");
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("İsteğe bağlı. Yazarsan bildirimin kimden geldiğini biliriz.");
    ImGui::SameLine(0, ImGui::GetFontSize());
}
static void oyuncu_hazirla() {
    std::wstring yol = oyuncu_yolu(); std::string o;
    if (oku(oyuncu_yolu(L"isim.txt"), o)) { std::string t = ad_temiz(o); AcquireSRWLockExclusive(&g_isim_k); g_ad = t; ReleaseSRWLockExclusive(&g_isim_k); } o.clear();
    if (oku(yol, o) && o.size() >= 17 && o[0] == 'r') { g_oyuncu = o.substr(0, 17); return; }
    if (yol != g_veri + L"oyuncu.txt" && oku(g_veri + L"oyuncu.txt", o) && o.size() >= 17 && o[0] == 'r') g_oyuncu = o.substr(0, 17);
    else {
        unsigned char r[8] = {}; BCryptGenRandom(nullptr, r, sizeof r, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
        char h[18] = "r"; for (int i = 0; i < 8; i++) sprintf(h + 1 + i * 2, "%02x", r[i]); g_oyuncu = h;
    }
    HANDLE f = CreateFileW(yol.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(f, g_oyuncu.data(), (DWORD)g_oyuncu.size(), &w, nullptr); CloseHandle(f); }
}
// ÇALDI, SORUN BİLDİRİLMEDİ: Gönder'e basılınca oyunda çalmış, işaretlenmemiş replik için "calindi" yazılır; mod yalnız
// OLANI söyler, yargıyı okuyan taraf çıkarır. Yarısından azı çalmış replik yazılmaz (yarıda kesilen söz); sonra tam
// çalarsa o zaman yazılır. TEKRAR YOK: bir (replik, sürüm) için bir kez yazılır (kararlar.tsv'den geri okunur),
// gönderim sayacı (gonderildi.txt) aynı satırı ikinci kez yollamaz; sunucu da (oyuncu numarası, ses, sürüm) başına SON
// kaydı sayar. Çağıran g_vk'yı okuyabilir durumda olmalı. Altyazıda sürüm 0 ile, dublajda oyunda çalan ses sürümüyle
// yazılır.
struct Duyulan { std::string ses; bool alt, cok; };     // alt: altyazı olarak mı değerlendirildi · cok: yarısından çoğu çaldı mı
typedef std::vector<Duyulan> Duyulanlar;
static int calinanlari_yaz(const Duyulanlar& sesler, int* yarim = nullptr) {   // yarim: yarısından azı çaldığı için yazılmayan replik sayısı · dönüş: yazılan replik; -1: karar dosyasına yazılamadı
    int n = 0; bool hata = false;
    for (auto& ad : sesler) {
        auto i = g_dizin.find(kucuk(ad.ses)); if (i == g_dizin.end()) continue;
        const Satir& s = g_satir[i->second]; int v = ad.alt ? 0 : oyundaki(s); if (ad.alt ? altyazi_yok(s) : !v) continue;   // olmayan altyazı değerlendirilmez
        Rapor r = g_rapor[anahtar(s.ses, v)]; if (r.sorunlu() && !r.isaret && !karar_yaz(s.ses, "isaret", v)) { hata = true; break; }   // 0.10 ve öncesinden kalan işaretsiz etiket: listede ×, sunucuya da × gitsin
        if (r.sorunlu() || !r.notu.empty()) continue; // yalnız etiket / kelime / not girilmiş replik de bildirilmiş sayılır: sunucu son kaydı sayar
        if (r.calindi) continue;
        if (!ad.cok) { if (yarim) (*yarim)++; continue; }
        if (!karar_yaz(s.ses, "calindi", v)) { hata = true; break; }
        n++;
    }
    if (!g_adres.empty()) gonder_iste();
    return hata ? -1 : n;
}
static void gonderim_satiri() {                     // pencerenin en altı, satırın sonu: gönderim durumu (adres varsa)
    LONG b = g_bekleyen, g = g_gonderilen; char y[200] = "";
    if (!g_adres.empty()) {
        if (g_gonder_hata) sprintf(y, "   |   Gönderilemedi (internet?), %ld satır sırada; sonra yeniden denenir.", b);
        else sprintf(y, "   |   Gönderilmeyi bekleyen: %ld  ·  bu oturumda gönderilen: %ld", b, g);
        ImGui::SameLine(); float kalan = ImGui::GetContentRegionAvail().x;
        if (ImGui::CalcTextSize(y).x > kalan) sprintf(y, g_gonder_hata ? "|  Gönderilemedi: %ld" : "|  Bekleyen: %ld", b);
        if (ImGui::CalcTextSize(y).x <= kalan) { ImGui::AlignTextToFramePadding(); ImGui::TextColored(g_gonder_hata ? SARI : SOLUK, "%s", y); }
    }
    if (g_sina) g_yer["simdi_gonder|sag"] = ImVec2(ImGui::GetItemRectMax().x, ImGui::GetWindowPos().x + ImGui::GetWindowSize().x);   // satırın sonu pencereye sığıyor mu
}
static void gonder_dugmesi() {                      // "Hepsini gönder": isimden hemen sonra, yeri yazılara göre değişmez
    bool bas = dugme("Hepsini gönder", "simdi_gonder");
    if (bas) {                                      // ciz() g_vk'yı okuma kilidiyle tutuyor
        ULONGLONG su = GetTickCount64(); const bool notlar = notlari_yaz(); AcquireSRWLockShared(&g_ck); Duyulanlar hepsi;      // dublajda Türkçe çalmayan replik gitmez; altyazıda duyulan her replik
        for (auto& c : g_calan) { bool alt = altyazi_kipi(c.tr); if (alt || c.tr) hepsi.push_back({c.ses, alt, c.cogu_caldi(su)}); } ReleaseSRWLockShared(&g_ck);
        int n = calinanlari_yaz(hepsi); menu_sonucu_dusur();      // menüde bekleyen sonuç varsa düşer: özet artık bu basışın
        if (n >= 0 && notlar) { char d[140]; sprintf(d, "%d replik \"çalındı\" diye %s", n, g_adres.empty() ? "kaydedildi" : "eklendi"); g_durum = d; }      // yazılamadıysa g_durum hatayı söylüyor
    }
    ImGui::SameLine(0, ImGui::GetFontSize());
}

// Oyunun Esc menüsü açıkken sağ üstte, pencere çerçevesi OLMADAN yarı saydam satırlar: SON 8 DİNLENEN replik. [✓|×] 
// tek düğme, iki yarım: geçerli olan renkli, öteki silik; basınca öbürüne geçer. Dinlenip işaretlenmeyen = ✓ (sorun
// bildirilmedi). Fare üstündeki satır parlar ve sola doğru uzar, ötekiler soluklaşır. Altta iki küçük düğme: Ayrıntılı
// panel · Gönder. Gönder: listede GÖRÜNENLER — ✓ olanlar "calindi" diye yazılır (calinanlari_yaz), × olanlar zaten
// kayıtlı; adres varsa hemen gider. Fare ancak Tab ile bize geçince tıklanır (g_menu_fare; bkz. KİP: ALTYAZI kipinde
// satır = konuşan + Türkçe altyazı, ▶ ve "ses n/m" YOK (ses İngilizce), [✓|×] ve Gönder sürüm 0 ile yazar. Altta solda
// KİP ANAHTARI [ Altyazı | Dublaj | Kapalı ]. KAPALI kipte liste yerine tek soluk satır + anahtar.
static const int MENU_SATIR = 8;                    // Esc listesinde en çok satır
static std::string g_menu_calan;                    // "ses|tr" ya da "ses|en": hangi düğme çalıyor (vurgu için)
static std::string g_menu_bilgi;                    // Gönder'den sonraki kısa bilgi
// "Gönder"in SONUCU: basışın numarası (g_gonder_no) bitince (g_gonder_biten) yazı geçişin özetine (g_sonuc) döner.
static int g_menu_bilgi_tur = 0;                    // sınama için: 1 gönderiliyor, 2 gönderildi, 3 yeni bir şey yok, 4 işlendi (adres yok), 5 sunucu reddetti, 6 yeni bir şey yok (yarıda kalan var), 7 bir bölümü gitti, 8 bir bölümü gitti ama reddedilen de var, 9 kaydedilemedi
static int g_gonder_yarim = 0;                      // son "Gönder"de yarıda kaldığı için yazılmayan replik; -1: listede Türkçesi çalan replik yoktu
static void onay_ciz(ImDrawList* c, ImVec2 m, float u, ImU32 renk, float k) { c->AddLine(ImVec2(m.x - u, m.y), ImVec2(m.x - u * 0.3f, m.y + u * 0.7f), renk, k); c->AddLine(ImVec2(m.x - u * 0.3f, m.y + u * 0.7f), ImVec2(m.x + u, m.y - u * 0.7f), renk, k); }
static void carpi_ciz(ImDrawList* c, ImVec2 m, float u, ImU32 renk, float k) { c->AddLine(ImVec2(m.x - u, m.y - u), ImVec2(m.x + u, m.y + u), renk, k); c->AddLine(ImVec2(m.x - u, m.y + u), ImVec2(m.x + u, m.y - u), renk, k); }
static bool simge(const std::string& kimlik, int tur, bool etkin, bool vurgu, const char* ipucu, const char* yazi = nullptr) {   // tur: 0 çal, 1 yazılı (EN / ses 2/3)
    float b = ImGui::GetFrameHeight(), g = tur == 1 ? ImGui::GetFont()->CalcTextSizeA(ImGui::GetFontSize() * 0.72f, FLT_MAX, 0, yazi).x + b * 0.7f : b; ImGui::BeginDisabled(!etkin);
    bool r = ImGui::InvisibleButton(kimlik.c_str(), ImVec2(g, b)); bool ust = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
    ImGui::EndDisabled(); iz(kimlik);
    ImVec2 a = ImGui::GetItemRectMin(), z = ImGui::GetItemRectMax(), m((a.x + z.x) / 2, (a.y + z.y) / 2); auto* c = ImGui::GetWindowDrawList();
    c->AddRectFilled(a, z, vurgu ? IM_COL32(52, 128, 210, 235) : ust && etkin ? IM_COL32(255, 255, 255, 70) : IM_COL32(255, 255, 255, 28), b * 0.5f);
    ImU32 renk = !etkin ? IM_COL32(255, 255, 255, 55) : IM_COL32(242, 242, 242, 255); float u = b * 0.2f;
    if (tur == 0) c->AddTriangleFilled(ImVec2(m.x - u * 0.75f, m.y - u), ImVec2(m.x - u * 0.75f, m.y + u), ImVec2(m.x + u * 1.05f, m.y), renk);
    else { float k = ImGui::GetFontSize() * 0.72f; ImVec2 t = ImGui::GetFont()->CalcTextSizeA(k, FLT_MAX, 0, yazi); c->AddText(ImGui::GetFont(), k, ImVec2(m.x - t.x / 2, m.y - t.y / 2), renk, yazi); }
    if (ust && ipucu) ImGui::SetTooltip("%s", ipucu);
    return r && etkin;
}
// [✓|×]: sorunlu=false → ✓ yanar (kayitli: gönderilmiş/onaylanmış = dolu yeşil; değilse yeşil çerçeve), sorunlu=true → × kırmızı yanar
static bool durum_dugmesi(const std::string& kimlik, bool sorunlu, bool kayitli) {
    float b = ImGui::GetFrameHeight(); bool r = ImGui::InvisibleButton(kimlik.c_str(), ImVec2(b * 2.1f, b)); bool ust = ImGui::IsItemHovered(); iz(kimlik);
    ImVec2 a = ImGui::GetItemRectMin(), z = ImGui::GetItemRectMax(); float o = (a.x + z.x) / 2, y = (a.y + z.y) / 2, u = b * 0.19f; auto* c = ImGui::GetWindowDrawList();
    c->AddRectFilled(a, z, IM_COL32(255, 255, 255, ust ? 55 : 26), b * 0.5f);
    ImU32 yesil = IM_COL32(86, 200, 120, 255), kirmizi = IM_COL32(235, 90, 82, 255), silik = IM_COL32(255, 255, 255, 60);
    if (!sorunlu) { if (kayitli) c->AddRectFilled(a, ImVec2(o, z.y), yesil, b * 0.5f, ImDrawFlags_RoundCornersLeft); else c->AddRect(ImVec2(a.x + 1, a.y + 1), ImVec2(o, z.y - 1), yesil, b * 0.5f, ImDrawFlags_RoundCornersLeft, 1.6f); }
    else c->AddRectFilled(ImVec2(o, a.y), z, kirmizi, b * 0.5f, ImDrawFlags_RoundCornersRight);
    onay_ciz(c, ImVec2((a.x + o) / 2, y), u, sorunlu ? silik : kayitli ? IM_COL32(10, 30, 16, 255) : yesil, 2.4f);
    carpi_ciz(c, ImVec2((o + z.x) / 2, y), u * 0.85f, sorunlu ? IM_COL32_WHITE : silik, 2.4f);
    if (ust) ImGui::SetTooltip("%s", sorunlu ? "Sorunlu diye işaretli. Bas: işareti kaldır" : "Sorun bildirilmedi. Bas: sorunlu diye işaretle");
    return r;
}
// [eksik] (0.7): Türkçe çalmayan replikte [✓|×] yerine. [✓|×] ile aynı boy (satırların sağ kenarı hizalı kalsın). İşaretliyse kırmızı
// dolu, değilse soluk çerçeve. Bas: dublajı eksik / geri al (Tab'ın yazdığının aynısı).
static bool eksik_dugmesi(const std::string& kimlik, bool isaretli) {
    float b = ImGui::GetFrameHeight(); bool r = ImGui::InvisibleButton(kimlik.c_str(), ImVec2(b * 2.1f, b)); bool ust = ImGui::IsItemHovered(); iz(kimlik);
    ImVec2 a = ImGui::GetItemRectMin(), z = ImGui::GetItemRectMax(); auto* c = ImGui::GetWindowDrawList();
    if (isaretli) c->AddRectFilled(a, z, IM_COL32(235, 90, 82, 255), b * 0.5f);
    else { c->AddRectFilled(a, z, IM_COL32(255, 255, 255, ust ? 55 : 26), b * 0.5f); c->AddRect(ImVec2(a.x + 1, a.y + 1), ImVec2(z.x - 1, z.y - 1), IM_COL32(235, 90, 82, ust ? 220 : 130), b * 0.5f, 0, 1.4f); }
    float k = ImGui::GetFontSize() * 0.72f; ImVec2 t = ImGui::GetFont()->CalcTextSizeA(k, FLT_MAX, 0, "eksik");
    c->AddText(ImGui::GetFont(), k, ImVec2((a.x + z.x - t.x) / 2, (a.y + z.y - t.y) / 2), isaretli ? IM_COL32_WHITE : IM_COL32(255, 255, 255, ust ? 230 : 150), "eksik");
    if (ust) ImGui::SetTooltip("%s", isaretli ? "Dublajı eksik diye işaretli. Bas: geri al" : "Bu replik Türkçe çalmıyor. Bas: dublajı eksik diye işaretle");
    return r;
}
static std::string sigdir(const std::string& s, float w) {   // metni w piksele sığdır (UTF-8 harfini bölmeden)
    if (ImGui::CalcTextSize(s.c_str()).x <= w) return s;
    size_t n = s.size(); while (n > 0) { n--; while (n && ((uint8_t)s[n] & 0xC0) == 0x80) n--; std::string k = s.substr(0, n) + "…"; if (ImGui::CalcTextSize(k.c_str()).x <= w) return k; }
    return "…";
}
static bool hap_dugme(const char* kimlik, const char* yazi, float w, float h, ImU32 renk, ImU32 renk_ust) {
    ImVec2 a = ImGui::GetCursorScreenPos(); bool b = ImGui::InvisibleButton(kimlik, ImVec2(w, h)); iz(kimlik); bool u = ImGui::IsItemHovered(); auto* c = ImGui::GetWindowDrawList();
    c->AddRectFilled(a, ImVec2(a.x + w, a.y + h), u ? renk_ust : renk, h * 0.5f);
    ImVec2 ts = ImGui::CalcTextSize(yazi); c->AddText(ImVec2(a.x + (w - ts.x) / 2, a.y + (h - ts.y) / 2), IM_COL32_WHITE, yazi); return b;
}
// KİP ANAHTARI: yan yana üç bölmeli tek hap düğme, geçerli konum dolu renkli ([✓|×] düğmesinin üslubu). Dil okunamadıysa
// (BILINMIYOR) Dublaj yalnız ÇERÇEVELİ durur: varsayılan bu ama oyuncu henüz seçmedi (satır satır karar sürüyor); basınca kesinleşir.
static const struct { int kip; const char* yazi; const char* ipucu; } KIP_KONUM[] = {
    {KIP_ALTYAZI, "Altyazı", "Yalnız Türkçe altyazı değerlendirilir (ses İngilizce çalıyorsa bunu seç)"},
    {KIP_DUBLAJ, "Dublaj", "Türkçe ses ve altyazı değerlendirilir"},
    {KIP_KAPALI, "Kapalı", "Mod kapanır: hiçbir şey göstermez, kaydetmez, göndermez"}};
static float kip_anahtari_eni() {
    float g = 0; for (auto& q : KIP_KONUM) g += ImGui::GetFont()->CalcTextSizeA(ImGui::GetFontSize() * 0.72f, FLT_MAX, 0, q.yazi).x + ImGui::GetFrameHeight() * 0.7f;
    return g;
}
static int kip_anahtari() {                         // imlecin olduğu yere çizer; dönüş: basılan (geçerliden farklı) konumun kipi, yoksa -1
    float kf = ImGui::GetFontSize() * 0.72f, b = ImGui::GetFrameHeight(); auto* c = ImGui::GetWindowDrawList(); int basilan = -1;
    ImVec2 a0 = ImGui::GetCursorScreenPos(); c->AddRectFilled(a0, ImVec2(a0.x + kip_anahtari_eni(), a0.y + b), IM_COL32(255, 255, 255, 26), b * 0.5f);
    int gecerli = g_kip == KIP_BILINMIYOR ? KIP_DUBLAJ : (int)g_kip; ImGui::PushID("kip");
    for (int i = 0; i < 3; i++) {
        auto& q = KIP_KONUM[i]; ImVec2 ts = ImGui::GetFont()->CalcTextSizeA(kf, FLT_MAX, 0, q.yazi);
        if (i) ImGui::SameLine(0, 0);
        bool r = ImGui::InvisibleButton(KIP_ADI[q.kip], ImVec2(ts.x + b * 0.7f, b)), ust = ImGui::IsItemHovered(); iz(std::string("kip:") + KIP_ADI[q.kip]);
        ImVec2 a = ImGui::GetItemRectMin(), z = ImGui::GetItemRectMax(); bool bu = q.kip == gecerli;
        ImDrawFlags kose = i == 0 ? ImDrawFlags_RoundCornersLeft : i == 2 ? ImDrawFlags_RoundCornersRight : ImDrawFlags_RoundCornersNone;
        ImU32 dolgu = q.kip == KIP_KAPALI ? IM_COL32(128, 132, 140, 235) : IM_COL32(52, 128, 210, 235);
        if (bu && g_kip != KIP_BILINMIYOR) c->AddRectFilled(a, z, dolgu, b * 0.5f, kose);
        else if (bu) c->AddRect(ImVec2(a.x + 1, a.y + 1), ImVec2(z.x - 1, z.y - 1), dolgu, b * 0.5f, kose, 1.6f);
        else if (ust) c->AddRectFilled(a, z, IM_COL32(255, 255, 255, 45), b * 0.5f, kose);
        c->AddText(ImGui::GetFont(), kf, ImVec2((a.x + z.x - ts.x) / 2, (a.y + z.y - ts.y) / 2), bu ? IM_COL32(242, 242, 242, 255) : IM_COL32(255, 255, 255, ust ? 200 : 115), q.yazi);
        if (ust) ImGui::SetTooltip("%s", q.ipucu);
        if (r && q.kip != g_kip) basilan = q.kip;
    }
    ImGui::PopID(); return basilan;
}
static void kip_yaz() {                             // kip.txt: "<kip>⇥<o anki oyun dili>" (yarım dosya kalmasın: önce geçici ad)
    DeleteFileW((g_veri + L"kip.tmp").c_str()); ekle(L"kip.tmp", std::string(KIP_ADI[g_kip]) + "\t" + g_dil + "\n");
    MoveFileExW((g_veri + L"kip.tmp").c_str(), (g_veri + L"kip.txt").c_str(), MOVEFILE_REPLACE_EXISTING);
}
static void kip_sec(int yeni) {                     // anahtara basıldı (çizim iş parçacığı): kip kesinleşir, diske yazılır
    // kapalı açıldıysa oyuncu numarası hiç üretilmedi: gönderim başlamadan (kip değişmeden) hazır olsun
    if (yeni != KIP_KAPALI && !g_adres.empty() && g_oyuncu.empty()) oyuncu_hazirla();
    int eski = g_kip; InterlockedExchange(&g_kip, yeni); kip_yaz();
    g_ib = IsaretBildirim(); g_secili.clear();      // eski kipin bildirimi / seçili repliği (sürümü kipe bağlı) kalmasın
    if (!g_menu_calan.empty()) { cal("", 0); g_menu_calan.clear(); }
    if (yeni != KIP_KAPALI) g_ilk_kare = GetTickCount64();   // yeni kipin açılış yazısı (hangi tuş neyi işaretler) 30 sn yeniden görünür
    else menu_sonucu_dusur();                                // gönderim durur: yarım kalan "Gönder"in sonucu mod yeniden açılınca yazılmasın
    gunluk("kip degisti: %s -> %s (oyuncu secimi, oyun dili %s)", KIP_ADI[eski], KIP_ADI[yeni], g_dil.empty() ? "okunamadi" : g_dil.c_str());
}
static void menu_katmani() {
    ImVec2 e = ImGui::GetIO().DisplaySize; float p = ImGui::GetFontSize(), W = e.x * 0.27f, fh = ImGui::GetFrameHeight(), sh = fh + p * 0.45f, ara = p * 0.28f;
    ImGui::SetNextWindowPos(ImVec2(e.x - p * 1.4f, e.y * 0.025f), ImGuiCond_Always, ImVec2(1, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(p * 0.8f, 0)); ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ara, p * 0.3f));
    std::string ac; bool panel = false; static int ust_satir = -1; int yeni_ust = -1;   // ust_satir: önceki karede farenin üstünde olduğu satır
    int kip_yeni = -1;                              // anahtara basıldıysa: pencere bittikten sonra uygulanır (kare ortasında kip değişmesin)
    bool cizilir = ImGui::Begin("##menu", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing);
    if (cizilir && g_kip == KIP_KAPALI) {
        // KAPALI: liste, düğme, gönderim yok. Tek soluk satır + anahtar: tespit yanılırsa (yama başka dil yuvasına kurulmuş, Steam kaydı
        // farklı) oyuncu modu buradan açar. Yazı uzun olabildiği için anahtar hep ALT satırda, ikisi de sağa yaslı (dar pencerede taşmaz).
        auto* c = ImGui::GetWindowDrawList(); ImU32 renk = IM_COL32(215, 218, 224, g_menu_fare ? 215 : 135);
        std::string t = "Türkçe geri bildirim modu kapalı (oyun dili: " + (g_dil.empty() ? std::string("bilinmiyor") : g_dil) + ")   "
                      + (g_menu_fare ? g_tus_adi + " / Esc: oyunun menüsüne dön" : g_tus_adi + ": modu aç");
        float tw = ImGui::CalcTextSize(t.c_str()).x, gen = std::max(W, tw + p * 0.6f), kw = kip_anahtari_eni(); ImVec2 q = ImGui::GetCursorScreenPos();
        c->AddText(ImVec2(q.x + gen - tw + 1, q.y + 1), IM_COL32(0, 0, 0, 160), t.c_str()); c->AddText(ImVec2(q.x + gen - tw, q.y), renk, t.c_str());
        ImGui::Dummy(ImVec2(gen, ImGui::GetTextLineHeight()));
        q = ImGui::GetCursorScreenPos(); ImGui::SetCursorScreenPos(ImVec2(q.x + gen - kw, q.y + p * 0.15f)); kip_yeni = kip_anahtari();
    } else if (cizilir) {
        auto* c = ImGui::GetWindowDrawList();
        auto bilgi = [&](const std::string& t, ImU32 renk) {     // zeminsiz, gölgeli yazı; sığmazsa alt satıra iner (1280 ve altı ekranda uzun sonuç yazıları sağdan kesiliyordu)
            ImVec2 q = ImGui::GetCursorScreenPos(); const float en = W - p * 0.6f; const ImVec2 b = ImGui::CalcTextSize(t.c_str(), nullptr, false, en);
            for (float g : {1.f, 0.f}) c->AddText(ImGui::GetFont(), p, ImVec2(q.x + p * 0.6f + g, q.y + g), g ? IM_COL32(0, 0, 0, 200) : renk, t.c_str(), nullptr, en);
            ImGui::Dummy(ImVec2(W, b.y)); if (g_sina) g_yer["bilgi|sag"] = ImVec2(q.x + p * 0.6f + b.x, c->GetClipRectMax().x);
        };
        {                                           // BAŞLIK. Tuş adları klavye tuşu gibi renkli kutuda
            ImU32 renk = g_menu_fare ? IM_COL32(120, 190, 255, 255) : IM_COL32(235, 235, 235, 230);
            ImVec2 q = ImGui::GetCursorScreenPos(); float x = q.x + p * 0.6f, y = q.y;
            auto yazi = [&](const std::string& t) { c->AddText(ImVec2(x + 1, y + 1), IM_COL32(0, 0, 0, 200), t.c_str()); c->AddText(ImVec2(x, y), renk, t.c_str()); x += ImGui::CalcTextSize(t.c_str()).x; };
            auto tus = [&](const std::string& t) {
                ImVec2 b = ImGui::CalcTextSize(t.c_str()); float px = p * 0.35f, py = p * 0.1f;
                c->AddRectFilled(ImVec2(x, y - py), ImVec2(x + b.x + px * 2, y + b.y + py), IM_COL32(240, 176, 60, 255), p * 0.3f);
                c->AddText(ImVec2(x + px, y), IM_COL32(20, 20, 24, 255), t.c_str()); x += b.x + px * 2;
            };
            yazi(gorunum_altyazi() ? "Türkçe altyazı · son replikler"
                                   : "Türkçe dublaj · son dinlenenler"); x += p * 1.6f;
            tus(g_tus_adi);
            if (g_menu_fare) { yazi(" / "); tus("Esc"); yazi(": oyunun menüsüne dön"); } else yazi(": listeyi kullan");
            ImGui::Dummy(ImVec2(W, ImGui::GetTextLineHeight() + p * 0.2f));
        }
        AcquireSRWLockShared(&g_ck); auto son = g_calan; ReleaseSRWLockShared(&g_ck);
        AcquireSRWLockShared(&g_vk); int k = 0; Duyulanlar gorunen; ULONGLONG su_g = GetTickCount64();
        for (auto& cl : son) {
            auto i = g_dizin.find(kucuk(cl.ses)); if (i == g_dizin.end()) continue;
            // ALTYAZI: duyulan her replik (değerlendirilen metin, sürüm 0). DUBLAJ: Türkçe çalmayan replik (Türkçe
            // bankadan gelmedi ya da kurulu sürümü yok) de listede: ▶ soluk, [✓|×] yerine [eksik]; satıra basınca
            // panelde altyazısı bildirilir. "Gönder" ona "calindi" yazmaz. Metni hiç bilinmeyen Türkçesiz konuşma
            // listeyi doldurmasın diye yalnız eksik diye işaretlendiyse görünür.
            const Satir& s = g_satir[i->second]; bool alt = altyazi_kipi(cl.tr); int v = alt ? 0 : oyundaki(s);
            bool yok = (!alt && (!cl.tr || !v)) || metinsiz_eksik(s, cl.tr); if (yok) v = 0;   // eksik_satiri ile aynı (son çalış = cl)
            if (hukumsuz(s, cl.tr) || (yok && altyazisiz(s) && !eksik_mi(s.ses))) continue;
            if (k >= MENU_SATIR) break;
            Rapor rp; { auto q = g_rapor.find(anahtar(s.ses, v)); if (q != g_rapor.end()) rp = q->second; }
            const Surum* x = alt || yok ? nullptr : surum_bul(s, v); std::string tr = x ? x->dosya : ""; if (!yok) gorunen.push_back({s.ses, alt, cl.cogu_caldi(su_g)});
            ImGui::PushID(k); ImVec2 a = ImGui::GetCursorScreenPos(); bool bu = ust_satir == k, baska = ust_satir >= 0 && !bu;
            float uz = bu ? p * 0.7f : 0;           // üstündeki satır sola doğru uzar
            if (g_menu_fare && ImGui::IsMouseHoveringRect(a, ImVec2(a.x + W, a.y + sh + p * 0.3f), false)) yeni_ust = k;
            c->AddRectFilled(ImVec2(a.x - uz, a.y), ImVec2(a.x + W, a.y + sh), IM_COL32(8, 10, 14, bu ? 240 : baska ? 120 : g_menu_fare ? 205 : 150), sh * 0.5f);
            if (bu) c->AddRect(ImVec2(a.x - uz, a.y), ImVec2(a.x + W, a.y + sh), IM_COL32(120, 190, 255, 200), sh * 0.5f, 0, 1.5f);
            // sağdaki düğmelerin genişliği: ▶ + (EN) + [✓|×] + (ses n/m); altyazı kipinde ▶ ve ses n/m yok
            int adet = 0, sira = 0; for (auto& q : s.surumler) if (!q.dosya.empty()) { adet++; if (q.no == v) sira = adet; }
            char degis[24]; sprintf(degis, "ses %d/%d", sira ? sira : 1, adet ? adet : 1); float kf = ImGui::GetFontSize() * 0.72f;
            float sag = (alt ? 0 : fh + ara) + fh * 2.1f + sh * 0.3f;
            if (!s.en_wav.empty()) sag += ImGui::GetFont()->CalcTextSizeA(kf, FLT_MAX, 0, "EN").x + fh * 0.7f + ara;
            ImGui::SetCursorScreenPos(ImVec2(a.x + sh * 0.4f - uz, a.y + (sh - fh) / 2));
            if (ImGui::InvisibleButton("satir", ImVec2(W - sh * 0.4f - sag + uz, fh))) ac = s.ses;          // metne basınca ayrıntılı panel o replikte
            iz("menu_satir:" + s.ses);
            {   ImVec2 t0 = ImGui::GetItemRectMin(); float y = t0.y + (fh - ImGui::GetTextLineHeight()) / 2; int al = baska ? 120 : 255;
                std::string ad = s.konusan.empty() ? "?" : s.konusan, mt = s.tr.empty() && s.en.empty() ? (s.video ? "(video, altyazısı yok)" : "(altyazısı yok)") : s.tr.empty() ? s.en : s.tr; float aw = ImGui::CalcTextSize(ad.c_str()).x;
                c->AddText(ImVec2(t0.x, y), IM_COL32(255, 255, 255, al), ad.c_str());
                c->AddText(ImVec2(t0.x + aw + p * 0.5f, y), IM_COL32(205, 208, 214, baska ? 100 : bu ? 255 : 210), sigdir(mt, W - sh * 0.4f - sag + uz - aw - p * 0.6f).c_str());
            }
            ULONGLONG su_c = GetTickCount64();
            bool caliyor = g_caliyor && (g_cal_banka ? (g_fsb_caliyor != 0 || su_c - g_cal_an < 800) : su_c < g_caliyor_bitis);
            bool c_tr = caliyor && g_menu_calan == s.ses + "|tr", c_en = caliyor && g_menu_calan == s.ses + "|en";
            if (!alt) { ImGui::SameLine(0, ara);    // ▶ yalnız dublajda: altyazı kipinde Türkçe ses yok
                if (simge("menu_cal:" + s.ses, 0, !tr.empty(), c_tr, c_tr ? "Durdur" : yok ? "Türkçe sesi yok" : "Türkçesini çal")) { if (c_tr) cal("", 0); else { cal(tr, x->sure, s.ses + "|tr"); g_menu_calan = s.ses + "|tr"; } } }
            if (!s.en_wav.empty()) { ImGui::SameLine(0, ara); if (simge("menu_en:" + s.ses, 1, true, c_en, c_en ? "Durdur" : "İngilizcesini çal", "EN")) { if (c_en) cal("", 0); else { cal(s.en_wav, 60, s.ses + "|en"); g_menu_calan = s.ses + "|en"; } } }
            ImGui::SameLine(0, ara);
            if (yok) {                              // 0.7: Türkçe çalmayan replik: [eksik] (sürüm 0)
                if (eksik_dugmesi("menu_eksik:" + s.ses, rp.eksik)) { karar_yaz(s.ses, rp.eksik ? "eksik_geri" : "eksik", 0); gunluk("menu: %s -> %s", s.ses.c_str(), rp.eksik ? "eksik geri" : "eksik"); }
            } else if (durum_dugmesi("menu_durum:" + s.ses, rp.sorunlu(), rp.onay || rp.calindi)) {   // etiket / kelimeyle bildirilmiş replik de × (panelle aynı)
                if (rp.sorunlu()) isaret_kaldir(s.ses, v, rp);
                else karar_yaz(s.ses, "isaret", v);
                gunluk("menu: %s -> %s", s.ses.c_str(), rp.sorunlu() ? "isaret geri" : "sorunlu");
            }
            ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + sh)); ImGui::Dummy(ImVec2(W, 0));
            ImGui::PopID(); k++;
        }
        if (!k) bilgi(gorunum_altyazi() ? "Henüz replik duyulmadı. Hatalı altyazı görünce oyunda " + g_tus_adi + "." : "Henüz Türkçe replik dinlenmedi. Bozuk ses duyunca oyunda " + g_tus_adi + ".", IM_COL32(220, 220, 225, 200));
        if (g_gonder_no && g_gonder_biten - g_gonder_no >= 0) {   // "Gönder"in geçişi bitti: sonucu söyle
            AcquireSRWLockShared(&g_sonuc_k); const GonderSonuc s = g_sonuc; ReleaseSRWLockShared(&g_sonuc_k);
            char d[200] = ""; ULONGLONG sure = 6000; g_gonder_no = 0; g_menu_bilgi_tur = 2;
            if (GetTickCount64() - s.an > 20000) { sure = 0; g_menu_bilgi_tur = 0; }      // menü kapalıyken çoktan bitmiş: dakikalar sonra açılınca şimdi olmuş gibi yazılmaz
            else if (s.gitti && s.hata && s.red) { sprintf(d, "%ld satır alındı, %ld satır reddedildi, %ld satır sırada; sonra yeniden denenir.", s.alinan, s.red, s.bekleyen); g_menu_bilgi_tur = 8; }
            else if (s.gitti && s.hata) { sprintf(d, "%ld satır gönderildi, %ld satır sırada; sonra yeniden denenir.", s.gitti, s.bekleyen); g_menu_bilgi_tur = 7; }
            else if (s.gitti && s.red && !s.alinan) { sprintf(d, "Sunucu kabul etmedi (%ld satır). Günlüğe yazıldı.", s.red); g_menu_bilgi_tur = 5; }
            else if (s.gitti && s.red) sprintf(d, "Gönderildi: %ld satır alındı, %ld satır reddedildi.", s.alinan, s.red);
            else if (s.gitti) sprintf(d, "Gönderildi (%ld satır). Teşekkürler!", s.gitti);
            else if (s.hata) { sure = 0; g_menu_bilgi_tur = 0; }      // hata satırı aşağıda kalıcı görünür
            else { strcpy(d, g_gonder_yarim < 0 ? "Türkçesi çalmayan replik \"çalındı\" sayılmaz; gönderilecek yeni bir şey yok." : g_gonder_yarim ? "Yarıda kalan replik \"çalındı\" sayılmaz; gönderilecek yeni bir şey yok." : "Bunlar daha önce gönderilmiş; gönderilecek yeni bir şey yok.");
                   sure = 5000; g_menu_bilgi_tur = g_gonder_yarim > 0 ? 6 : 3; }
            g_menu_bilgi = d; g_menu_bilgi_bitis = GetTickCount64() + sure;
        }
        // ALT: solda kip anahtarı, sağa yaslı iki küçük düğme. Üçü yan yana sığmıyorsa (dar pencere) anahtar kendi satırında, sağa yaslı ve sonuç
        // yazısının ÜSTÜNDE: altında olsaydı yazı çıkınca aşağı kayar, "Gönder"e çift tıklayanın ikinci tıklaması "Kapalı"ya denk gelirdi (4:3 ekran).
        const float w1 = ImGui::CalcTextSize("Ayrıntılı panel").x + p * 1.6f, w2 = ImGui::CalcTextSize("Gönder").x + p * 1.8f, h = fh + p * 0.15f, kw = kip_anahtari_eni(); const bool sigar = p * 0.6f + kw + ara * 4 + w1 + w2 <= W;
        if (!sigar) { ImVec2 q = ImGui::GetCursorScreenPos(); ImGui::SetCursorScreenPos(ImVec2(q.x + W - kw, q.y + p * 0.15f)); kip_yeni = kip_anahtari(); }
        if (g_gonder_no || GetTickCount64() < g_menu_bilgi_bitis) bilgi(g_menu_bilgi, g_menu_bilgi_tur >= 7 ? IM_COL32(240, 205, 90, 255) : IM_COL32(140, 220, 160, 255));   // sonuç gelene dek "Gönderiliyor" durur
        else if (!g_adres.empty() && g_gonder_hata) bilgi("Gönderilemedi (internet?). Sonra yeniden denenir.", IM_COL32(240, 205, 90, 255));
        {
            ImVec2 q = ImGui::GetCursorScreenPos();
            if (sigar) { ImGui::SetCursorScreenPos(ImVec2(q.x + p * 0.6f, q.y + p * 0.15f + (h - fh) / 2)); kip_yeni = kip_anahtari(); }
            ImGui::SetCursorScreenPos(ImVec2(q.x + W - w1 - w2 - ara * 2, q.y + p * 0.15f));
            if (hap_dugme("menu_panel", "Ayrıntılı panel", w1, h, IM_COL32(30, 34, 42, g_menu_fare ? 225 : 140), IM_COL32(60, 68, 84, 240))) panel = true;
            ImGui::SameLine(0, ara * 2);
            if (hap_dugme("menu_gonder", "Gönder", w2, h, IM_COL32(40, 96, 160, g_menu_fare ? 230 : 140), IM_COL32(52, 128, 210, 245)) && k) {
                g_gonder_yarim = 0; int n = -1; char d[140]; if (notlari_yaz()) n = calinanlari_yaz(gorunen, &g_gonder_yarim); else if (!g_adres.empty()) gonder_iste(); // panelden yazılamadan kalan not önce yazılır; yazılamıyorsa "calindi" da yazılmaz ama önceden kayıtlılar gider
                if (gorunen.empty()) g_gonder_yarim = -1;
                // Artık hüküm geçişin SONUCUNDAN verilir (yukarıda).
                g_gonder_no = 0;
                if (n < 0) { strcpy(d, "KAYDEDİLEMEDİ: kararlar.tsv yazılamıyor"); g_menu_bilgi_tur = 9; }
                else if (g_adres.empty()) { sprintf(d, "İşlendi: listedeki %d replik (%d yeni).", k, n); g_menu_bilgi_tur = 4; }
                else { sprintf(d, "Gönderiliyor: listedeki %d replik...", k); g_gonder_no = g_gonder_istek; g_menu_bilgi_tur = 1; }
                g_menu_bilgi = d; g_menu_bilgi_bitis = GetTickCount64() + 5000; gunluk("menu gonder: %d gorunen, %d yeni calindi", k, n);
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Listede görünenleri gönder: × olanlar \"sorunlu\", işaretsizler, yarısından çoğu çaldıysa, yalnız \"çalındı\" diye. Değişmeyen replik ikinci kez gönderilmez.");
        }
        ReleaseSRWLockShared(&g_vk);
    }
    ImGui::End(); ImGui::PopStyleVar(2); ust_satir = yeni_ust;
    if (kip_yeni >= 0) { kip_sec(kip_yeni); return; }
    if (!ac.empty() || panel) {
        cal("", 0); ac_kapat(); g_son_sec = ac.empty();   // ana düğme: en son çalan seçili gelir; satır: o replik
        if (!ac.empty()) { AcquireSRWLockShared(&g_vk); auto i = g_dizin.find(kucuk(ac)); if (i != g_dizin.end()) sec(g_satir[i->second]); ReleaseSRWLockShared(&g_vk); }
    }
}
// gamepad Start (XInput, 4 denetleyici): yalnız basılma anı. xinput1_4 yoksa 9_1_0 denenir; ikisi de yoksa hiç sayılmaz.
typedef DWORD (WINAPI *FnXGet)(DWORD, void*);
static bool start_basildi() {
    static FnXGet f = nullptr; static bool denendi = false; static WORD onceki[4] = {};
    if (!denendi) { denendi = true; HMODULE m = LoadLibraryW(L"xinput1_4.dll"); if (!m) m = LoadLibraryW(L"xinput9_1_0.dll"); if (m) f = (FnXGet)GetProcAddress(m, "XInputGetState"); }
    if (!f) return false;
    bool bas = false;
    for (DWORD i = 0; i < 4; i++) { BYTE st[16] = {}; if (f(i, st) != 0) { onceki[i] = 0; continue; } WORD d = *(WORD*)(st + 4);   // XINPUT_STATE: paket(4) + wButtons
        if ((d & 0x0010) && !(onceki[i] & 0x0010)) bas = true; onceki[i] = d; }                                       // 0x0010 = START
    return bas;
}
// ── MENÜ SİNYALLERİ ─────────────────────────────────────────────────────────────────────────────────────
// Esc menüsünün açık olduğunu menünün KENDİSİ bildirir (yama_yazisi.py MENÜ İŞARETİ: menü dosyasına eklenen klibin
// betiği). İki yol, birbirini denetler: DOSYA: betik 6 karede bir "TR_menu_<kare>.txt" dosyasını ister; oyun dosyayı
// Windows'a sorar, mod dosya çağrısında görür. PİKSEL: betik iki koyu kareyi ekranın görünen alanının sol üstüne (0,0)
// koyar; mod yalnız o köşenin birkaç pikselini okur. (SIN_FSC, betiğin fscommand yolu: bu derlemede kullanılmaz, yalnız
// sınama kapısı dener.) Ses duraklaması (eski yol) da durur. Sinyaller değişince ve 1,5 sn'den uzun çelişince günlüğe
// yazılır.
enum { SIN_DOSYA, SIN_PIKSEL, SIN_FSC, SIN_N };
static const char* SIN_ADI[SIN_N] = {"dosya", "piksel", "fscommand"};
static volatile LONGLONG g_sin_an[SIN_N] = {}; static volatile LONG g_sin_say[SIN_N] = {}, g_menu_kare = -1;
static void menu_dosya_sinyali(const char* yol, const char* kanal) {
    const char* p = yol ? strstr(yol, "TR_menu_") : nullptr; if (!p) return;
    if (!strncmp(p + 8, "kapandi", 7)) {            // oyun aynı isteği bir anda ~24 kez soruyor: günlüğe saniyede bir
        an_yaz(&g_sin_an[SIN_DOSYA], 0); InterlockedExchange(&g_menu_kare, -1); static volatile LONGLONG son = 0; ULONGLONG su = GetTickCount64();
        if (su - an_oku(&son) > 1000) { an_yaz(&son, su); gunluk("menu sinyali (dosya, %s): kapandi", kanal); } return; }
    InterlockedExchange(&g_menu_kare, atol(p + 8)); an_yaz(&g_sin_an[SIN_DOSYA], GetTickCount64());
    // günlüğe: ilk 3 istek + her Windows çağrısının İLK görülüşü. KİLİTSİZ: kanal adları sabit dizgi → işaretçi
    // karşılaştırması; yarış = çift satır.
    static const char* volatile gorulen[12] = {}; bool yeni = true;
    for (auto& g : gorulen) { if (g == kanal) { yeni = false; break; } if (!g) { g = kanal; break; } }
    if (InterlockedIncrement(&g_sin_say[SIN_DOSYA]) <= 3 || yeni) gunluk("menu sinyali (dosya): %s ile, %.40s", kanal, p);
}
static void menu_dosya_sinyali_w(const wchar_t* yol, const char* kanal) {
    const wchar_t* p = yol ? wcsstr(yol, L"TR_menu_") : nullptr; if (!p) return;
    char u[80] = ""; WideCharToMultiByte(CP_UTF8, 0, p, -1, u, sizeof u - 1, nullptr, nullptr); u[sizeof u - 1] = 0; // yalnız adın kendisi
    menu_dosya_sinyali(u, kanal);
}
// karşılaştırılan dizgi bizim komutumuz mu (ucuz ön denetim; "TR_menu_kapandi" (menü kapanırken) sinyali SIFIRLAR.
static inline void fsc_isle(bool kapandi) { if (kapandi) { an_yaz(&g_sin_an[SIN_FSC], 0); InterlockedExchange(&g_menu_kare, -1); } else { an_yaz(&g_sin_an[SIN_FSC], GetTickCount64()); InterlockedIncrement(&g_sin_say[SIN_FSC]); } }
static inline void fsc_bak(const wchar_t* a) {
    if (a && (a[0] | 32) == L't' && (a[1] | 32) == L'r' && a[2] == L'_' && !_wcsnicmp(a, L"TR_menu", 7)) fsc_isle(!_wcsnicmp(a, L"TR_menu_kapandi", 15));
}
static inline void fsc_bak_a(const char* a) {
    if (a && (a[0] | 32) == 't' && (a[1] | 32) == 'r' && a[2] == '_' && !_strnicmp(a, "TR_menu", 7)) fsc_isle(!_strnicmp(a, "TR_menu_kapandi", 15));
}
typedef int (__cdecl *FnWkar)(const wchar_t*, const wchar_t*); typedef int (__cdecl *FnAkar)(const char*, const char*);
static FnWkar a_wcsicmp, a_wcscmp; static FnAkar a_stricmp;
// PİKSEL: oyunun karesi (bizim çizimimizden ÖNCE) sol üst 96x96'lık köşeden iki hazırlık dokusuna sırayla kopyalanır,
// bir sonraki ölçümde okunur (ekran kartını bekletmez). Köşe şeridinin İKİ rengi her biri en az 3 piksel → işaret var.
static volatile LONG g_isaret_a = 0, g_isaret_b = 0;  // son ölçümde en az / en çok bulunan bant renginin piksel sayısı (sınama + günlük)
static const int ISARET_RENK[2][3] = {{255, 0, 0}, {255, 255, 255}};   // yama_yazisi.ISARET_RENKLER: kırmızı-beyaz köşe şeridi (yalnız 0/255)
static bool g_isaret_gordu = false;                 // bu oturumda köşe işareti en az bir kez görüldü mü (betikli menü kurulu)
static int isaret_olc(IDXGISwapChain* s, bool olc) { // dönüş: -1 yeni sonuç yok, -2 ölçülemiyor, 0 işaret yok, 1 işaret var
    static ID3D11Texture2D* k[2] = {}; static bool dolu[2] = {}; static int sira = 0; static UINT kw = 0, kh = 0; static DXGI_FORMAT kf = DXGI_FORMAT_UNKNOWN;
    static int bos = 0; int sonuc = -1; static ID3D11Device* kd = nullptr;
    if (!olc) { dolu[0] = dolu[1] = false; return -1; }   // ölçüm dönemi bitti: eski kopya okunmasın
    if (kd != g_d) { for (auto& t : k) if (t) { t->Release(); t = nullptr; } kw = kh = 0; kd = g_d; dolu[0] = dolu[1] = false; }   // aygıt değişti: eski aygıtın dokusu yeni bağlama verilmez
    if (++bos < 6) return -1; bos = 0;
    ID3D11Texture2D* b = nullptr; if (FAILED(s->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&b))) return -2;
    D3D11_TEXTURE2D_DESC d; b->GetDesc(&d); DXGI_FORMAT f = d.Format;
    bool rgba = f == 27 || f == 28 || f == 29, bgra = f == 87 || f == 88 || f == 90 || f == 91;
    if ((!rgba && !bgra) || d.SampleDesc.Count > 1) { static bool yazildi = false; if (!yazildi) { yazildi = true; gunluk("menu isareti olculemiyor: bicim %d ornek %u", f, d.SampleDesc.Count); } b->Release(); return -2; }
    UINT w = std::min(96u, d.Width), h = std::min(96u, d.Height);
    if (w != kw || h != kh || f != kf) {
        for (auto& t : k) if (t) { t->Release(); t = nullptr; }
        D3D11_TEXTURE2D_DESC e = d; e.Width = w; e.Height = h; e.MipLevels = 1; e.ArraySize = 1; e.Usage = D3D11_USAGE_STAGING; e.BindFlags = 0;
        e.CPUAccessFlags = D3D11_CPU_ACCESS_READ; e.MiscFlags = 0;
        for (auto& t : k) if (FAILED(g_d->CreateTexture2D(&e, nullptr, &t))) t = nullptr;
        kw = w; kh = h; kf = f; dolu[0] = dolu[1] = false;
    }
    int o = sira ^ 1; D3D11_MAPPED_SUBRESOURCE m;
    if (k[o] && dolu[o] && SUCCEEDED(g_c->Map(k[o], 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &m))) {
        int say[2] = {}, ri = rgba ? 0 : 2, bi = rgba ? 2 : 0;
        for (UINT y = 0; y < h; y++) { const uint8_t* p = (const uint8_t*)m.pData + y * m.RowPitch;
            for (UINT x = 0; x < w; x++, p += 4) {
                int R = p[ri], G = p[1], B = p[bi];
                for (int j = 0; j < 2; j++) if (abs(R - ISARET_RENK[j][0]) <= 3 && abs(G - ISARET_RENK[j][1]) <= 3 && abs(B - ISARET_RENK[j][2]) <= 3) { say[j]++; break; }
            } }
        g_c->Unmap(k[o], 0); dolu[o] = false;
        int en_az = std::min(say[0], say[1]), en_cok = std::max(say[0], say[1]);
        InterlockedExchange(&g_isaret_a, en_az); InterlockedExchange(&g_isaret_b, en_cok);
        sonuc = en_az >= 3;                         // iki rengin HER BİRİ
    }
    if (k[sira]) { D3D11_BOX x{0, 0, 0, w, h, 1}; g_c->CopySubresourceRegion(k[sira], 0, 0, 0, 0, b, 0, &x); dolu[sira] = true; sira ^= 1; }
    b->Release(); return sonuc;
}
static volatile LONG g_kapat_iste;
static void kare(IDXGISwapChain* s) {
    if (!hazirla(s)) return;
    if (InterlockedExchange(&g_kapat_iste, 0) && g_acik) ac_kapat();   // sınama kapısı
    video_satirlarini_ekle();                       // 0.7: oyunun açtığı konuşmalı videolar listeye
    if (!g_ilk_kare) g_ilk_kare = GetTickCount64();
    {   // MENÜ: işaretler 200 ms aynı kalınca kabul (geçişte titreme olmasın)
        static bool ham_son = false; static ULONGLONG degisim = 0; ULONGLONG su = GetTickCount64();
        HWND fg = GetForegroundWindow(); bool on2 = GetAncestor(fg, GA_ROOT) == GetAncestor(g_pencere, GA_ROOT);
        // menü: oyunun duraklattığı en az 1 ses kanalı. "Oyun önde" ŞART DEĞİL; odak kaybında da oyun sesleri
        // duraklatır → liste görünür kalır, oyuna dönünce kalkar. TUŞ KOŞULU: ara sahne başlarken de oyun ses
        // kanallarını duraklatıyor (günlük: 21:04:02, 11 kanal). Duraklama ancak Esc (ya da gamepad Start) basıldıktan
        // en çok 1,5 sn sonra başladıysa menü sayılır; tuşsuz duraklama günlüğe yazılır, liste çıkmaz.
        static bool esc_onceki = false;
        bool esc = a_gaks && (a_gaks(VK_ESCAPE) & 0x8000) != 0; if (esc && !esc_onceki) an_yaz(&g_tus_an, su); esc_onceki = esc;
        if (start_basildi()) an_yaz(&g_tus_an, su);
        ULONGLONG tus_an = an_oku(&g_tus_an);       // ileti süzgeci de yazar (kısa Esc vuruşu düşük kare hızında kaçmasın)
        // MENÜ SİNYALLERİ (yukarıda): dosya / piksel. Biri açılınca, Esc'den sonraki 3 sn içindeyse menü sayılır ve sinyal
        // sürdükçe menü kalır (ana menüde de aynı dosya çalışır, orada Esc yok → sayılmaz).
        static bool piksel = false; static bool sin_once[SIN_N] = {}; static bool sinyal_tuslu = false, sinyal_once = false; static int sin_satir = 0;
        static ULONGLONG celiski_bas = 0, sinyal_son = 0; static bool celiski_yazildi = false;
        bool s_dosya = taze(an_oku(&g_sin_an[SIN_DOSYA]), su, 700), s_fsc = false;
        bool donem = taze(tus_an, su, 3000) || piksel || s_dosya || s_fsc || g_menu;
        bool olc = donem && !g_acik;
        int io = isaret_olc(s, olc);
        if (io >= 0) { piksel = io == 1; if (piksel) g_isaret_gordu = true; } else if (io == -2 || !olc) piksel = false; // ölçülemiyorsa / ölçülmüyorsa "var" kalmasın
        bool sn[SIN_N] = {s_dosya, piksel, s_fsc};
        if ((sn[0] != sin_once[0] || sn[1] != sin_once[1] || sn[2] != sin_once[2]) && ++sin_satir <= 600)
            gunluk("menu sinyalleri: dosya %d piksel %d%s · ses %ld kanal · kare %ld · kose bantlari en az %ld en cok %ld", sn[0], sn[1], "",
                   (long)g_dur_adet, (long)g_menu_kare, (long)g_isaret_a, (long)g_isaret_b);
        for (int i = 0; i < SIN_N; i++) sin_once[i] = sn[i];
        // ÇELİŞKİ: sinyaller 1,5 sn'den uzun farklı
        bool farkli = sn[0] != sn[1];
        if (farkli && !g_acik) { if (!celiski_bas) celiski_bas = su; if (!celiski_yazildi && su - celiski_bas > 1500) { celiski_yazildi = true;
                gunluk("CELISKI menu sinyalleri: dosya %d piksel %d%s (1,5 sn'den uzun)", sn[0], sn[1], ""); } }
        else { celiski_bas = 0; celiski_yazildi = false; }
        bool sinyal = sn[0] || sn[1] || sn[2];
        // MENÜ BAĞLAMI: 2 Pause, 3 Save, 4 PauseLoad, 24 SpecialPause, 48 Pause No DLC → duraklatma (1, liste açılır)
        // 17 Start, 18 DifficultyScreen, 19-23, 25-45, 50 → ana menü / oyun dışı (2, liste HİÇ açılmaz) 5-16 (Ayarlar),
        // 46, 47, 49 → ortak ekranlar (önceki bağlamı sürdürür) kr < 0 (kapandi) → 0 bilinmiyor (önceki karenin sonraki
        // açılışa sızmasını önler).
        static int baglam = 0; static LONG kare_once = -1; LONG kr = g_menu_kare;    // 0 bilinmiyor, 1 duraklatma, 2 ana menü
        if (kr != kare_once) {
            int y = kr < 0 ? 0
                  : (kr == 2 || kr == 3 || kr == 4 || kr == 24 || kr == 48) ? 1
                  : ((kr >= 17 && kr <= 45 && kr != 24) || kr == 50) ? 2 : baglam;
            if (y != baglam && y > 0) gunluk("menu baglami: %s (kare %ld)", y == 1 ? "duraklatma" : "ana menu", (long)kr);
            baglam = y; kare_once = kr;
        }
        // MANDAL: sinyal Esc'den sonraki 3 sn içinde başladıysa menü. Kısa kesintide (takılma, Alt+Tab ile kare hızı
        // düşmesi) MANDAL düşmez: ancak sinyal 1,5 sn kesintisiz yoksa bırakılır. Liste ise yalnız sinyal varken
        // çizilir: kesintide kapanır, sinyal dönünce Esc'siz geri gelir. Sınamada da Esc şart (kapı 30 basar).
        if (sinyal) { if (!sinyal_once && !sinyal_tuslu) sinyal_tuslu = taze(tus_an, su, 3000); sinyal_son = su; }
        else if (sinyal_tuslu && su - sinyal_son > 1500) sinyal_tuslu = false;
        sinyal_once = sinyal;
        // MENÜ BETİĞİ GÖRÜLDÜYSE ses yolu kapanır: betikli menü dosyası kuruluysa ses duraklaması yalnız yanlış alarm
        // üretir (ara sahnede Esc, menüden sonra duraklı kalan tek kanal). Eski paket (betiksiz) kuruluysa ses yolu
        // yedek olarak sürer.
        bool betik = g_sin_say[SIN_DOSYA] > 0 || g_isaret_gordu;
        static bool tuslu = false; static bool dur_onceki = false; static LONG adet_onceki = 0; LONG adet = g_dur_adet; bool dur = adet >= 1;
        if (dur && !dur_onceki) { tuslu = g_sina || (tus_an && su - tus_an < 1500); if (!tuslu) gunluk("tussuz duraklatma (ara sahne?): menu sayilmadi"); }
        // tuşsuz duraklama sürerken Esc'ye basılır ve duraklayan kanal ARTARSA o da menüdür (yoksa sayı 0'a inene kadar liste hiç çıkmazdı)
        else if (dur && !tuslu && adet > adet_onceki && tus_an && su - tus_an < 1500) { tuslu = true; gunluk("duraklama surerken Esc: menu sayildi"); }
        dur_onceki = dur; adet_onceki = adet;
        bool menu_sinyali = sinyal && (baglam == 1 || (baglam == 0 && sinyal_tuslu));   // bağlam bilinmiyorsa Esc mandalı
        bool ham = g_menu_sina || (!betik && dur && tuslu) || menu_sinyali;               // liste yalnız sinyal varken; mandal kesintiyi aşar
        static int bil_son = -1; int bil = on2 * 10 + (g_dur_adet >= 1);
        // GİZLİLİK: eskiden öndeki pencerenin sınıfı + BAŞLIĞI da yazılıyordu → oyuncu Alt+Tab ile tarayıcıya, sohbete
        // geçince o pencerenin başlığı gunluk.txt'ye düşüyordu (günlük sorun bildirirken paylaşılıyor). Artık yalnız
        // "oyun önde mi".
        if (bil != bil_son) { bil_son = bil; gunluk("menu sinyali: onde %d, duraklatilan kanal %ld", on2, (long)g_dur_adet); }
        if (ham != ham_son) { ham_son = ham; degisim = su; }
        bool m = ham && su - degisim > 200 && !g_acik && g_liste_hazir;
        if (m != g_menu) {
            g_menu = m; gunluk("oyun menusu %s", m ? "acildi" : "kapandi"); if (m) { InterlockedExchange(&g_di_x, 0); InterlockedExchange(&g_di_y, 0); }
            if (!m) { g_menu_ustte = false; if (!g_acik) { menu_fare(false); if (!g_menu_calan.empty()) { cal("", 0); g_menu_calan.clear(); } } }
        }
    }
    bool onde = GetAncestor(GetForegroundWindow(), GA_ROOT) == GetAncestor(g_pencere, GA_ROOT);
    // İŞARET tuşu (Tab): Alt basılıyken sayılmaz (Alt+Tab pencere değiştirir)
    static bool it = false; bool t = !g_sina && g_isaret_tusu && (a_gaks(g_isaret_tusu) & 0x8000) != 0 && !(a_gaks(VK_MENU) & 0x8000);
    if (t && !it && g_menu && !g_acik && onde) menu_fare(!g_menu_fare);              // Esc menüsünde Tab: fare bize / oyuna
    else if ((t && !it && !g_acik && onde && g_liste_hazir) || InterlockedExchange(&g_isaret_iste, 0)) isaretle();
    if (InterlockedExchange(&g_menu_fare_birak, 0)) menu_fare(false);
    it = t;
    ImGuiIO& io = ImGui::GetIO(); LARGE_INTEGER n; QueryPerformanceCounter(&n);
    io.DeltaTime = std::max(0.0001f, std::min(0.5f, (float)(n.QuadPart - g_son.QuadPart) / g_frek.QuadPart)); g_son = n;
    io.DisplaySize = ImVec2((float)g_en, (float)g_boy); io.MouseDrawCursor = BIZDE;   // fare bizdeyken imleci biz çizeriz
    if (BIZDE) girisi_ver();
    else { io.AddMousePosEvent(-FLT_MAX, -FLT_MAX); io.AddMouseButtonEvent(0, false); }   // menü yokken fare bizde değil (basılıyken geri verilen düğme sonradan tıklanmış sayılmasın)
    ImGui_ImplDX11_NewFrame(); ImGui::NewFrame(); if (g_sina) g_yer.clear();   // sınama: yalnız bu karede çizilen öğeler bulunsun
    if (g_acik) ciz(); else { rozet(); isaret_ciz(); if (g_menu) menu_katmani(); }
    ImGui::Render();
    // oyunun çizim hedefini sakla, ekrana çiz, geri koy (öteki D3D durumunu ImGui'nin kendisi saklayıp geri koyar)
    ID3D11RenderTargetView* eski[8] = {}; ID3D11DepthStencilView* dsv = nullptr; g_c->OMGetRenderTargets(8, eski, &dsv);
    g_c->OMSetRenderTargets(1, &g_rtv, nullptr); ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    g_c->OMSetRenderTargets(8, eski, dsv); for (auto* x : eski) if (x) x->Release(); if (dsv) dsv->Release();
}
static void kare_guvenli(IDXGISwapChain* s) {       // bizim hatamız oyunu düşürmesin: hata olursa pencere kapanır, oyun sürer
    if (g_bozuk) return;
    __try { kare(s); }
    __except (EXCEPTION_EXECUTE_HANDLER) { g_bozuk = true; InterlockedExchange(&g_acik, 0); InterlockedExchange(&g_menu_fare, 0);   // girdi oyuna döner
        a_clip(g_clip_var ? &g_clip : nullptr); gunluk("HATA: pencere cizimi coktu (kod 0x%lx); bu oturumda kapali", GetExceptionCode()); }
}
static HRESULT __stdcall k_present(IDXGISwapChain* s, UINT a, UINT b) { if (!(b & DXGI_PRESENT_TEST)) kare_guvenli(s); return a_present(s, a, b); }
static HRESULT __stdcall k_present1(IDXGISwapChain1* s, UINT a, UINT b, const DXGI_PRESENT_PARAMETERS* p) { if (!(b & DXGI_PRESENT_TEST)) kare_guvenli(s); return a_present1(s, a, b, p); }
static HRESULT __stdcall k_boyut(IDXGISwapChain* s, UINT n, UINT w, UINT h, DXGI_FORMAT f, UINT b) {
    if (g_rtv && s == g_sc) { g_rtv->Release(); g_rtv = nullptr; }       // eski hedef bırakılmazsa boyut değişimi başarısız olur
    return a_boyut(s, n, w, h, f, b);
}
static void zincir_izle(IDXGISwapChain* s) {
    if (void* e = vt_degistir(s, 8, (void*)k_present)) a_present = (FnPresent)e;
    if (void* e = vt_degistir(s, 13, (void*)k_boyut)) a_boyut = (FnBoyut)e;
    IDXGISwapChain1* s1;
    if (SUCCEEDED(s->QueryInterface(__uuidof(IDXGISwapChain1), (void**)&s1))) { if (void* e = vt_degistir(s1, 22, (void*)k_present1)) a_present1 = (FnPresent1)e; s1->Release(); }
    gunluk("swapchain izleniyor");
}
static HRESULT __stdcall k_zincir(void* f, IUnknown* d, DXGI_SWAP_CHAIN_DESC* t, IDXGISwapChain** c) {
    HRESULT h = a_zincir(f, d, t, c); if (SUCCEEDED(h) && c && *c) zincir_izle(*c); return h;
}
static HRESULT __stdcall k_zincir2(void* f, IUnknown* d, HWND w, const DXGI_SWAP_CHAIN_DESC1* t, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* fs, IDXGIOutput* o, IDXGISwapChain1** c) {
    HRESULT h = a_zincir2(f, d, w, t, fs, o, c); if (SUCCEEDED(h) && c && *c) zincir_izle(*c); return h;
}
static HRESULT (WINAPI *a_fab)(REFIID, void**); static HRESULT (WINAPI *a_fab0)(REFIID, void**);
static void fabrika_izle(void* f) {
    if (void* e = vt_degistir(f, 10, (void*)k_zincir)) a_zincir = (FnZincir)e;
    IDXGIFactory2* f2;
    if (SUCCEEDED(((IUnknown*)f)->QueryInterface(__uuidof(IDXGIFactory2), (void**)&f2))) { if (void* e = vt_degistir(f2, 15, (void*)k_zincir2)) a_zincir2 = (FnZincir2)e; f2->Release(); }
}
static void* dxgi_asil(const char* ad) { HMODULE m = LoadLibraryW(L"dxgi.dll"); return m ? (void*)GetProcAddress(m, ad) : nullptr; }   // gecikmeli içe aktarmada ilk çağrıda
static HRESULT (WINAPI *a_aygit11)(IDXGIAdapter*, D3D_DRIVER_TYPE, HMODULE, UINT, const D3D_FEATURE_LEVEL*, UINT, UINT, ID3D11Device**, D3D_FEATURE_LEVEL*, ID3D11DeviceContext**);
static HRESULT WINAPI k_aygit11(IDXGIAdapter* a, D3D_DRIVER_TYPE t, HMODULE m, UINT f, const D3D_FEATURE_LEVEL* l, UINT n, UINT v, ID3D11Device** d, D3D_FEATURE_LEVEL* o, ID3D11DeviceContext** c) {
    HRESULT h = a_aygit11(a, t, m, f, l, n, v, d, o, c);      // ikinci yol: ekran kartı nesnesinden fabrikaya ulaş (oyun fabrikayı nasıl alırsa alsın)
    IDXGIDevice* x; IDXGIAdapter* y; IDXGIFactory* z;
    if (SUCCEEDED(h) && d && *d && SUCCEEDED((*d)->QueryInterface(__uuidof(IDXGIDevice), (void**)&x))) {
        if (SUCCEEDED(x->GetAdapter(&y))) { if (SUCCEEDED(y->GetParent(__uuidof(IDXGIFactory), (void**)&z))) { fabrika_izle(z); z->Release(); } y->Release(); }
        x->Release(); gunluk("D3D11 aygiti izleniyor");
    }
    return h;
}
static HRESULT WINAPI k_fab(REFIID i, void** c) { if (!a_fab) *(void**)&a_fab = dxgi_asil("CreateDXGIFactory1"); if (!a_fab) return E_FAIL; HRESULT h = a_fab(i, c); if (SUCCEEDED(h) && c && *c) fabrika_izle(*c); return h; }
static HRESULT WINAPI k_fab0(REFIID i, void** c) { if (!a_fab0) *(void**)&a_fab0 = dxgi_asil("CreateDXGIFactory"); if (!a_fab0) return E_FAIL; HRESULT h = a_fab0(i, c); if (SUCCEEDED(h) && c && *c) fabrika_izle(*c); return h; }

static decltype(&CreateFileW) a_cfw = CreateFileW; static decltype(&CreateFileA) a_cfa = CreateFileA;
static HANDLE WINAPI k_cfw(LPCWSTR y, DWORD a, DWORD b, LPSECURITY_ATTRIBUTES c, DWORD d, DWORD e, HANDLE f) {
    HANDLE h = a_cfw(y, a, b, c, d, e, f); DWORD hk = GetLastError();          // oyun GetLastError'a bakabilir: koru
    __try { menu_dosya_sinyali_w(y, "CreateFileW"); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    SetLastError(hk); return h;
}
static HANDLE WINAPI k_cfa(LPCSTR y, DWORD a, DWORD b, LPSECURITY_ATTRIBUTES c, DWORD d, DWORD e, HANDLE f) {
    HANDLE h = a_cfa(y, a, b, c, d, e, f); DWORD hk = GetLastError();
    __try { menu_dosya_sinyali(y, "CreateFileA"); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    SetLastError(hk); return h;
}
// MENÜ SİNYALİ için öteki dosya sorguları (oyun dosyayı açmadan önce var mı diye sorabilir; hangisini kullandığı günlükte görünür)
static decltype(&GetFileAttributesW) a_gfaw = GetFileAttributesW; static decltype(&GetFileAttributesA) a_gfaa = GetFileAttributesA;
static decltype(&GetFileAttributesExW) a_gfxw = GetFileAttributesExW; static decltype(&GetFileAttributesExA) a_gfxa = GetFileAttributesExA;
static decltype(&FindFirstFileW) a_fffw = FindFirstFileW; static decltype(&FindFirstFileA) a_fffa = FindFirstFileA;
typedef FILE* (__cdecl *FnWfopen)(const wchar_t*, const wchar_t*); typedef FILE* (__cdecl *FnFopen)(const char*, const char*);
static FnWfopen a_wfopen; static FnFopen a_fopen;
#define SINYAL_SAR(cagri, isaretle) { DWORD hk = GetLastError(); __try { isaretle; } __except (EXCEPTION_EXECUTE_HANDLER) {} SetLastError(hk); return cagri; }
static DWORD WINAPI k_gfaw(LPCWSTR y) { auto r = a_gfaw(y); SINYAL_SAR(r, menu_dosya_sinyali_w(y, "GetFileAttributesW")) }
static DWORD WINAPI k_gfaa(LPCSTR y) { auto r = a_gfaa(y); SINYAL_SAR(r, menu_dosya_sinyali(y, "GetFileAttributesA")) }
static BOOL WINAPI k_gfxw(LPCWSTR y, GET_FILEEX_INFO_LEVELS l, LPVOID v) { auto r = a_gfxw(y, l, v); SINYAL_SAR(r, menu_dosya_sinyali_w(y, "GetFileAttributesExW")) }
static BOOL WINAPI k_gfxa(LPCSTR y, GET_FILEEX_INFO_LEVELS l, LPVOID v) { auto r = a_gfxa(y, l, v); SINYAL_SAR(r, menu_dosya_sinyali(y, "GetFileAttributesExA")) }
static HANDLE WINAPI k_fffw(LPCWSTR y, LPWIN32_FIND_DATAW v) { auto r = a_fffw(y, v); SINYAL_SAR(r, menu_dosya_sinyali_w(y, "FindFirstFileW")) }
static HANDLE WINAPI k_fffa(LPCSTR y, LPWIN32_FIND_DATAA v) { auto r = a_fffa(y, v); SINYAL_SAR(r, menu_dosya_sinyali(y, "FindFirstFileA")) }
static FILE* __cdecl k_wfopen(const wchar_t* y, const wchar_t* k) { auto r = a_wfopen(y, k); int e = errno; SINYAL_SAR((errno = e, r), menu_dosya_sinyali_w(y, "_wfopen")) }   // errno da korunur
static FILE* __cdecl k_fopen(const char* y, const char* k) { auto r = a_fopen(y, k); int e = errno; SINYAL_SAR((errno = e, r), menu_dosya_sinyali(y, "fopen")) }

// ── 8) DINPUT8 VEKİLİ + KURULUM ───────────────────────────────────────────────────────────────────────────────
static FARPROC gercek(const char* ad) {             // sistem dinput8.dll (32 bit süreçte System32 → SysWOW64 kendiliğinden)
    static HMODULE m;
    if (!m) { wchar_t y[MAX_PATH]; GetSystemDirectoryW(y, MAX_PATH); lstrcatW(y, L"\\dinput8.dll"); m = LoadLibraryW(y); }
    return m ? GetProcAddress(m, ad) : nullptr;
}
extern "C" HRESULT WINAPI Vekil_DirectInput8Create(HINSTANCE h, DWORD v, REFIID i, void** c, IUnknown* u) {
    auto f = (HRESULT (WINAPI*)(HINSTANCE, DWORD, REFIID, void**, IUnknown*))gercek("DirectInput8Create"); if (!f) return E_FAIL;
    HRESULT r = f(h, v, i, c, u);
    if (!g_veri.empty() && SUCCEEDED(r) && c && *c) if (void* e = vt_degistir(*c, 3, (void*)k_aygit)) a_aygit = (FnAygit)e;
    return r;
}
extern "C" HRESULT WINAPI Vekil_DllCanUnloadNow() { return S_FALSE; }
extern "C" HRESULT WINAPI Vekil_DllGetClassObject(REFCLSID a, REFIID b, void** c) {
    auto f = (HRESULT (WINAPI*)(REFCLSID, REFIID, void**))gercek("DllGetClassObject"); return f ? f(a, b, c) : CLASS_E_CLASSNOTAVAILABLE;
}

// Sınama kapısı (yalnız YONETICI_SINA=1 ortamında): pencereyi aç/kapat, sahte fare, öğe yeri sor. Oyunda etkisiz.
static std::string epic_komut(const std::string& asil, const std::string& dil);   // aşağıda (EPIC DİL YÖNLENDİRMESİ)
extern "C" int WINAPI YoneticiSina_v(int is, float x, float y, int bas) {
    if (!g_sina) return 0;
    if (is == 1) { ac_kapat(); return g_acik; }
    if (is == 2) { g_sf.var = true; g_sf.x = x; g_sf.y = y; g_sf.bas = bas != 0; return 1; }
    if (is == 3) return g_liste_hazir;
    if (is == 4) return g_bozuk ? 1 : 0;
    if (is == 8) { InterlockedExchange(&g_kapat_iste, 1); return 1; }
    if (is == 5) { olay(2, 0, (wchar_t)bas); return 1; }
    if (is == 9) { InterlockedExchange(&g_isaret_iste, 1); return 1; }                       // işaret tuşu (bir sonraki karede, çizim iş parçacığında)
    if (is == 12) return g_ib.ses.empty() ? 0 : g_ib.baslik.rfind("Zaten", 0) == 0 ? 3 : (g_ib.kaldirildi ? 2 : 1);   // son işaret: 1 kondu, 2 kalktı, 3 zaten
    if (is == 10) { gonder_iste(); return 1; }       // "Şimdi gönder"
    if (is == 11) return g_gonderilen;
    if (is == 13) { g_menu_sina = bas != 0; return 1; }   // oyunun menüsü açıkmış gibi yap
    if (is == 14) return g_acik;
    if (is == 44) { InterlockedExchange(&g_sina_tus, bas); return bas; }                               // klavyede basılı tuş yok (takılı tuş sınaması)
    if (is == 15) return g_dur_adet;
    if (is == 16) { InterlockedExchange(&g_isaret_iste, 0); menu_fare(bas != 0); return g_menu_fare; }   // menüde fareyi al / ver (çizim iş parçacığı dışında: yalnız sınama)
    if (is == 17) return g_menu_fare;
    if (is == 18) { int n = 0; for (auto& q : g_rapor) n += q.second.isaret; return n; }             // işaretli (×) kayıt sayısı
    if (is == 26) { int n = 0; for (auto& q : g_rapor) n += q.second.eksik; return n; }              // eksik dublaj kaydı sayısı (0.7)
    if (is == 28 || is == 29) {                                                                      // 0.7 video: SINA_VIDEO(_SESSIZ) yolundaki videoyu oyun açmış gibi
        const char* y = getenv(is == 28 ? "SINA_VIDEO" : "SINA_VIDEO_SESSIZ"); if (!y) return -1;
        const char* a = strrchr(y, '\\'); size_t n0 = g_video_satir.size(); video_satiri(y, a ? a + 1 : y, bas == 0, (void*)1);   // bas 1: oyun İngilizce izi açmış gibi
        AcquireSRWLockShared(&g_vdk); int n = (int)(g_video_satir.size() + g_video_bekleyen.size() - n0); ReleaseSRWLockShared(&g_vdk); return n;   // eklenen satır sayısı
    }
    if (is == 30) { g_tus_an = GetTickCount64(); return 1; }                                         // Esc'ye basılmış gibi (menü işareti sınaması)
    if (is == 31) return g_isaret_a * 10000 + g_isaret_b;                                             // son ölçümün işaret piksel sayıları
    if (is == 33) { char y[40]; if (bas < 0) strcpy(y, "x\\TR_menu_kapandi.txt"); else sprintf(y, "x\\TR_menu_%d.txt", bas ? bas : 7); menu_dosya_sinyali(y, "sinama"); return g_menu_kare; }   // dosya isteği (kare bas; -1 kapandı)
    if (is == 34) { fsc_bak(L"TR_menu"); return 1; }
    if (is == 35) { fsc_bak(L"TR_menu_kapandi"); return 1; }                                        // menü kapanış fscommand'ı gelmiş gibi                                                // fscommand karşılaştırması gelmiş gibi
    if (is == 36) {                                                                                  // sınama: çalan ses zaman damgasını bas ms geriye çek (duvar saati geçişi)
        ULONGLONG kay = (ULONGLONG)(bas > 0 ? bas : 0);
        AcquireSRWLockExclusive(&g_ck);
        for (auto& x : g_calan) if (x.ses.empty() || x.ses[0] != '#') { x.an = x.an > kay ? x.an - kay : 0; if (x.bitti) x.bitti = x.bitti > kay ? x.bitti - kay : 1; for (ULONGLONG* q : {&x.canli, &x.sustu, &x.dur_bas}) if (*q) *q = *q > kay ? *q - kay : 1; }
        ReleaseSRWLockExclusive(&g_ck);
        AcquireSRWLockExclusive(&g_sonuc_k); g_sonuc.an -= std::min(g_sonuc.an, kay); ReleaseSRWLockExclusive(&g_sonuc_k);      // "Gönder"in sonucu da o kadar eskir
        return 1;
    }
    if (is == 37) { unsigned n = 0; for (unsigned char q : g_ib.ses) n = n * 31 + q; return (int)n; }           // sınama: son işaretin ses adı (sayıya çevrilmiş)
    if (is == 39) { video_bitti((void*)1); return 1; }        // sınama: video kapandı
    if (is == 40) { kanal_dur_guncelle((void*)1, bas != 0, true); return 1; }   // sınama: oyun videoyu duraklattı (bas 1) / sürdürdü (0)
    if (is == 41) { AcquireSRWLockShared(&g_ck); int c = bas >= 0 && (size_t)bas < g_calan.size() ? g_calan[bas].cogu_caldi(GetTickCount64()) : -1; ReleaseSRWLockShared(&g_ck); return c; }   // sınama: sondan bas'ıncı ses yarısından çoğunu çaldı mı
    if (is == 38) { olay(3, 0, 0, bas, true); olay(3, 0, 0, bas, false); return 1; }                  // sınama: panelde tuş (bas = sanal tuş kodu)
    if (is == 32) return g_menu ? 1 : 0;                                                             // menü katmanı açık mı
    if (is == 27) { std::string b = g_ib.baslik; return b.find("eksik") != std::string::npos ? 1 : 0; }   // son Tab bildirimi eksik dublaj mı (0.7)
    if (is == 19) return (int)g_sec.size();
    if (is == 21) { int n = 0; for (auto& q : g_rapor) n += q.second.yeniden; return n; }           // yeniden üretim listesindeki kayıt sayısı                                                          // elle seçilmiş ses sayısı
    if (is == 20) { int n = 0; for (auto& q : g_rapor) n += q.second.onay || q.second.calindi; return n; }   // onaylı / "calindi" kayıt sayısı
    if (is == 42) { g_menu_bilgi_bitis = 0; return 1; }       // sınama: Gönder'den sonraki yazının süresi dolmuş gibi
    if (is == 43) { AcquireSRWLockShared(&g_pk); int v = g_cal_var; ReleaseSRWLockShared(&g_pk); return v; }                  // sınama: işlenmeyi bekleyen ses isteği var mı
    if (is == 24) return g_gonder_no || GetTickCount64() < g_menu_bilgi_bitis ? g_menu_bilgi_tur : 0;                 // Gönder'den sonraki yazı (g_menu_bilgi_tur)
    if (is == 25) {                                                                                  // Epic: komut satırı dönüşümü (geçen durum sayısı, 5 olmalı)
        int n = 0;
        n += epic_komut("\"C:\\o\\B.exe\" -AUTH_LOGIN=x -epiclocale=tr -epicapp=abc", "it") == "\"C:\\o\\B.exe\" -AUTH_LOGIN=x -epiclocale=it -epicapp=abc";
        n += epic_komut("\"C:\\o\\B.exe\"", "ko") == "\"C:\\o\\B.exe\" -epiclocale=ko";
        n += epic_komut("a -epiclocale=en-US b -EpicLocale=tr", "it") == "a -epiclocale=it b -EpicLocale=it";
        n += epic_komut("x \"-epiclocale=tr\"", "it") == "x \"-epiclocale=it\"";
        n += epic_komut("x -epiclocale=tr", "") == "x -epiclocale=tr";
        return n;
    }
    if (is == 22) return g_kip;                                                                      // geçerli kip (0 dublaj, 1 altyazı, 2 kapalı, 3 bilinmiyor)
    if (is == 23) {                                                                                  // son karede çizilen, adı şu önekle başlayan öğe sayısı ("YOK" sınamaları)
        static const char* ON[] = {"menu_satir:", "menu_cal:", "menu_degis:", "cal:", "etiket:", "sorunlu:", "menu_", "menu_eksik:", "eksik:", "menu_durum:"};
        if (bas < 0 || bas >= (int)(sizeof ON / sizeof *ON)) return -1;
        int n = 0; for (auto& q : g_yer) n += q.first.compare(0, strlen(ON[bas]), ON[bas]) == 0; return n;
    }
    return 0;
}
extern "C" int WINAPI YoneticiDugme_v(const char* ad, float* xy) {
    if (!g_sina) return 0;
    auto i = g_yer.find(ad); if (i == g_yer.end()) return 0;
    xy[0] = i->second.x; xy[1] = i->second.y; return 1;
}

// OYUNUN DİLİ: Steam her oyun için steamapps\appmanifest_<no>.acf tutar (oyun steamapps\common\<oyun>\ içinde → oyun
// kökünün iki üstü). Valve'ın metin biçimi: "anahtar" "değer" çiftleri ve "anahtar" { … } blokları. İki "language"
// olabilir: "UserConfig" bloğundaki oyuncunun seçtiği (GEÇERLİ olan), "MountedConfig"teki diske en son kurulan.
// Dosyadan yalnız bu değer alınır; başka hiçbir alan okunup yazılmaz.
static std::string acf_dil(const std::string& ic, const char* blok) {     // blok: küçük harfle blok adı; dönüş: o bloktaki language değeri
    std::vector<std::string> yol; std::string anahtar; bool bekle = false;   // yol: içinde bulunulan bloklar; bekle: anahtar okundu, değeri / bloğu bekleniyor
    for (size_t i = 0; i < ic.size(); i++) {
        char c = ic[i];
        if (c == '{') { yol.push_back(kucuk(anahtar)); bekle = false; }
        else if (c == '}') { if (!yol.empty()) yol.pop_back(); bekle = false; }
        else if (c == '"') {
            std::string s; for (i++; i < ic.size() && ic[i] != '"'; i++) { if (ic[i] == '\\' && i + 1 < ic.size()) i++; s += ic[i]; }
            if (!bekle) { anahtar = s; bekle = true; continue; }
            bekle = false; if (yol.size() == 2 && yol[1] == blok && kucuk(anahtar) == "language") return s;
        }
    }
    return "";
}
// EPIC DİL YÖNLENDİRMESİ. Epic sürümünde oyun dili Steam'den değil, Epic uygulamasının oyunu başlatırken verdiği
// "-epiclocale=<dil>" argümanından gelir (uygulamanın kendi dili). Oyuncu "ek argüman" olarak ikinci bir -epiclocale
// yazınca işe yaramıyordu (EPIC.md). Çözüm: oyunun GetCommandLineA çağrısına girip değeri kurulu pakete göre "it"
// (dublaj) ya da "ko" (yalnız altyazı) yaparız → Epic uygulamasının dili değişmeden Türkçe yuva açılır. Yalnız EPIC
// kurulumunda devreye girer (Steam'de kanca hiç kurulmaz). Komut satırı GÜNLÜĞE YAZILMAZ (Epic oturum jetonu içerir).
// ini: epic_dil=ita | kor | kapali (yoksa otomatik).
static std::string g_epic_dil;                      // "", "it" ya da "ko"
static std::string epic_komut(const std::string& asil, const std::string& dil) {   // saf işlev: -epiclocale'in HER geçişinin değeri dil olur; hiç yoksa sona eklenir
    if (dil.empty()) return asil;
    std::string s = asil; bool var = false;
    for (size_t b = 0;;) {
        size_t p = kucuk(s).find("-epiclocale=", b); if (p == std::string::npos) break;
        size_t v = p + 12, e = v; while (e < s.size() && (uint8_t)s[e] > ' ' && s[e] != '"') e++;
        s.replace(v, e - v, dil); b = v + dil.size(); var = true;
    }
    return var ? s : s + " -epiclocale=" + dil;
}
static LPSTR (WINAPI *a_gcla)() = nullptr;
static SRWLOCK g_epic_kilit = SRWLOCK_INIT; static std::string g_epic_satir;
static LPSTR WINAPI k_gcla() {                       // oyun komut satırını sorar: bir kez üretilir, hep aynı tampon döner (asıl işlev de sabit tampon verir)
    AcquireSRWLockExclusive(&g_epic_kilit);
    if (g_epic_satir.empty()) { const char* asil = a_gcla ? a_gcla() : GetCommandLineA(); g_epic_satir = epic_komut(asil ? asil : "", g_epic_dil); }
    ReleaseSRWLockExclusive(&g_epic_kilit);
    return &g_epic_satir[0];
}
static std::string epic_dil_sec(const std::string& ayar) {   // g_oyun_kok kurulmuş olmalı
    std::string d = kucuk(ayar);
    if (d == "kapali" || d == "yok" || d == "0") return "";
    if (d == "ita" || d == "it") return "it";
    if (d == "kor" || d == "ko") return "ko";
    // Epic mi: Epic'in SDK'sı yüklü ya da oyunun klasöründe Epic'in kurulum kaydı (.egstore) var
    bool epic = GetModuleHandleW(L"EOSSDK-Win32-Shipping.dll") != nullptr || GetFileAttributesW((g_oyun_kok + L".egstore").c_str()) != INVALID_FILE_ATTRIBUTES;
    if (!epic) return "";
    auto var = [](const wchar_t* g) { return GetFileAttributesW((g_oyun_kok + g).c_str()) != INVALID_FILE_ATTRIBUTES; };
    if (var(L"TR_Dublaj\\liste.txt") || var(L"TR_yedek\\_kurulu\\TR_Dublaj.txt")) return "it";     // dublaj kuruluysa İtalyanca yuva
    if (var(L"TR_Altyazi\\liste.txt") || var(L"TR_yedek\\_kurulu\\TR_Altyazi.txt")) return "ko";   // yalnız altyazı: Korece yuva
    return "it";
}
static std::string dil_temiz(const std::string& d) {  // küçük harf, yalnız harf / rakam / _ (günlüğe ve kip.txt'ye dosyadan başka bir şey sızmasın)
    std::string o; for (char c : kucuk(d)) if (o.size() < 24 && ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) o += c;
    return o;
}
// g_dil + g_kip'i kurar; dönüş: kipin kaynağı (günlük için). Tespit BAŞLANGIÇ konumudur: italian → dublaj, koreana → altyazı, başka dil
// → kapalı, okunamadı → bilinmiyor (satır satır). Oyuncunun kip.txt'deki seçimi, dosyadaki dil şimdiki dille aynıysa onun yerine geçer.
static std::string kip_belirle() {
    if (g_sina) {                                   // sınamada Steam kaydı okunmaz: dil YONETICI_SINA_DIL'den (yoksa italian; "-" = okunamadı)
        char d[40]; DWORD n = GetEnvironmentVariableA("YONETICI_SINA_DIL", d, sizeof d); g_dil = n && n < sizeof d ? dil_temiz(d) : "italian";
    } else {
        std::string ic;
        if (oku(g_oyun_kok + L"..\\..\\appmanifest_" + genis(STEAM_NO) + L".acf", ic) && ic.size() < (1u << 20)) {
            g_dil = dil_temiz(acf_dil(ic, "userconfig")); if (g_dil.empty()) g_dil = dil_temiz(acf_dil(ic, "mountedconfig"));   // oyuncu hiç dil seçmediyse
        }
    }
    if (g_dil.empty() && !g_epic_dil.empty()) g_dil = g_epic_dil == "it" ? "italian" : "koreana";   // Epic: Steam kaydı yok, dili biz yönlendiriyoruz
    InterlockedExchange(&g_kip, g_dil.empty() ? KIP_BILINMIYOR : g_dil == "italian" ? KIP_DUBLAJ : g_dil == "koreana" ? KIP_ALTYAZI : KIP_KAPALI);
    std::string ic; if (!oku(g_veri + L"kip.txt", ic)) return "otomatik";
    ic = ic.substr(0, ic.find('\n')); satir_sonu(ic); auto p = bol(ic, '\t');
    for (int k = KIP_DUBLAJ; k <= KIP_KAPALI; k++) if (p[0] == KIP_ADI[k]) {
        if ((p.size() > 1 ? p[1] : "") != g_dil) return "otomatik; kip.txt yok sayildi: oyun dili degismis";
        InterlockedExchange(&g_kip, k); return "oyuncu secimi (kip.txt)";
    }
    return "otomatik; kip.txt anlasilmadi";
}
static void kur() {
    wchar_t y[MAX_PATH]; DWORD yn = GetModuleFileNameW(g_ben, y, MAX_PATH); if (!yn || yn >= MAX_PATH) return;
    wchar_t* k = wcsrchr(y, L'\\'); if (!k) return;
    std::wstring klasor(y, k + 1), ini_yol = klasor + INI_ADI;     // (eski lstrcpyW: oyun yolu 231+ karakterse yığını taşırıyordu)
    std::string ic; if (!oku(ini_yol, ic)) return;        // ini yok → mod kapalı, yalnız vekil
    // ini satırları: anahtar=değer (veri, isaret_tusu, gonder, paket, epic_dil). Eşittirsiz tek satır = veri klasörü (eski biçim).
    std::string veri, tus, adres, epic_ayar;
    for (std::string& l : bol(ic, '\n')) {
        while (!l.empty() && (uint8_t)l.back() <= ' ') l.pop_back(); size_t b = 0; while (b < l.size() && (uint8_t)l[b] <= ' ') b++; l.erase(0, b);
        if (l.empty() || l[0] == ';' || l[0] == '#' || l[0] == '[') continue;
        size_t e = l.find('='); if (e == std::string::npos) { veri = l; continue; }
        std::string a = kucuk(l.substr(0, e)), d = l.substr(e + 1); while (!a.empty() && a.back() == ' ') a.pop_back(); while (!d.empty() && d[0] == ' ') d.erase(0, 1);
        if (a == "veri") veri = d; else if (a == "isaret_tusu") tus = d; else if (a == "gonder") adres = d; else if (a == "paket") g_paket = d; else if (a == "epic_dil") epic_ayar = d;
    }
    g_oyun_kok = klasor + L"..\\..\\";                // DLL Build/Final (Epic'te Build/FinalEpic) içinde → oyunun klasörü iki üstte (bankadan çalma yolları buna göre)
    g_epic_dil = epic_dil_sec(epic_ayar);           // kip_belirle'den ÖNCE: Epic'te kip bu dilden çıkar
    if (veri.empty()) veri = "TurkceDublaj_GeriBildirim";      // toplulukta varsayılan: DLL'in yanındaki klasör
    if (veri.empty()) return;
    if (veri.back() != '\\') veri += '\\';
    g_veri = genis(veri); if (g_veri.size() < 2 || (g_veri[1] != L':' && g_veri[0] != L'\\')) g_veri = klasor + g_veri;   // göreli yol: DLL'in yanı
    CreateDirectoryW(g_veri.c_str(), nullptr);
    if (GetFileAttributesW(g_veri.c_str()) == INVALID_FILE_ATTRIBUTES) { g_veri.clear(); return; }
    if (!tus.empty()) { int v = tus_coz(tus); if (v) { g_isaret_tusu = v; g_tus_adi = tus; } }
    wchar_t s[8]; g_sina = GetEnvironmentVariableW(L"YONETICI_SINA", s, 8) > 0;      // oyuncu_hazirla'dan ÖNCE (sınamada gerçek numaraya dokunulmaz)
    std::string kaynak = kip_belirle();             // oyun dili → başlangıç kipi (ya da oyuncunun kayıtlı seçimi); kancalar HER kipte kurulur
    if (!adres.empty()) { g_adres = genis(adres); if (g_kip != KIP_KAPALI) oyuncu_hazirla(); }   // kapalı kipte oyuncu numarası üretilmez (açılınca: kip_sec)
    gunluk("=== oyun acildi (surec %lu)%s, %s %s, isaret tusu %s, gonderim %s ===", GetCurrentProcessId(), g_sina ? " SINAMA" : "",
           "topluluk", MOD_SURUM, g_tus_adi.c_str(), g_adres.empty() ? "kapali" : "acik");
    gunluk("oyun dili: %s -> %s kipi (%s)", g_dil.empty() ? "okunamadi" : g_dil.c_str(), KIP_ADI[g_kip], kaynak.c_str());
    if (HMODULE f = GetModuleHandleW(L"fmodex.dll")) {
        f_ad  = (FnAd) GetProcAddress(f, "?getName@Sound@FMOD@@QAG?AW4FMOD_RESULT@@PADH@Z");
        f_ust = (FnUst)GetProcAddress(f, "?getSubSoundParent@Sound@FMOD@@QAG?AW4FMOD_RESULT@@PAPAV12@@Z");
        f_boy = (FnBoy)GetProcAddress(f, "?getLength@Sound@FMOD@@QAG?AW4FMOD_RESULT@@PAII@Z");
    }
    if (HMODULE f = GetModuleHandleW(L"fmodex.dll")) {
        f_birak = (FnBirak)GetProcAddress(f, "?release@Sound@FMOD@@QAG?AW4FMOD_RESULT@@XZ"); f_kip = (FnKip)GetProcAddress(f, "?getMode@Sound@FMOD@@QAG?AW4FMOD_RESULT@@PAI@Z");
        f_caliyor = (FnCaliyor)GetProcAddress(f, "?isPlaying@Channel@FMOD@@QAG?AW4FMOD_RESULT@@PA_N@Z");
        f_alt = (FnAlt)GetProcAddress(f, "?getSubSound@Sound@FMOD@@QAG?AW4FMOD_RESULT@@HPAPAV12@@Z");
        f_kanal_stop = (FnKanalStop)GetProcAddress(f, "?stop@Channel@FMOD@@QAG?AW4FMOD_RESULT@@XZ");
        gunluk("banka calma: getSubSound=%d Channel::stop=%d", f_alt != nullptr, f_kanal_stop != nullptr);
        void* e; bool b = f_boy && iat("fmodex.dll", "?getLength@Sound@FMOD@@QAG?AW4FMOD_RESULT@@PAII@Z", (void*)k_boy, &e); gunluk("kancalar 4: getLength=%d release=%d getMode=%d isPlaying=%d", b, f_birak != nullptr, f_kip != nullptr, f_caliyor != nullptr);
    }
    bool p = iat("fmodex.dll", "?playSound@System@FMOD@@QAG?AW4FMOD_RESULT@@W4FMOD_CHANNELINDEX@@PAVSound@2@_NPAPAVChannel@2@@Z", (void*)k_play, (void**)&a_play);
    bool d1 = iat("dxgi.dll", "CreateDXGIFactory1", (void*)k_fab, (void**)&a_fab), d0 = iat("dxgi.dll", "CreateDXGIFactory", (void*)k_fab0, (void**)&a_fab0);
    d1 = d1 || iat_gecikmeli("dxgi.dll", "CreateDXGIFactory1", (void*)k_fab); d0 = d0 || iat_gecikmeli("dxgi.dll", "CreateDXGIFactory", (void*)k_fab0);
    bool d11 = iat("d3d11.dll", "D3D11CreateDevice", (void*)k_aygit11, (void**)&a_aygit11);
    bool ak = iat("fmodex.dll", "?createStream@System@FMOD@@QAG?AW4FMOD_RESULT@@PBDIPAUFMOD_CREATESOUNDEXINFO@@PAPAVSound@2@@Z", (void*)k_akis, (void**)&a_akis);
    bool se = iat("fmodex.dll", "?createSound@System@FMOD@@QAG?AW4FMOD_RESULT@@PBDIPAUFMOD_CREATESOUNDEXINFO@@PAPAVSound@2@@Z", (void*)k_ses, (void**)&a_ses);
    bool hw = false, ha = false;
    hw = iat("kernel32.dll", "CreateFileW", (void*)k_cfw, (void**)&a_cfw); ha = iat("kernel32.dll", "CreateFileA", (void*)k_cfa, (void**)&a_cfa);
    {   int n = iat("kernel32.dll", "GetFileAttributesW", (void*)k_gfaw, (void**)&a_gfaw) + iat("kernel32.dll", "GetFileAttributesA", (void*)k_gfaa, (void**)&a_gfaa)
              + iat("kernel32.dll", "GetFileAttributesExW", (void*)k_gfxw, (void**)&a_gfxw) + iat("kernel32.dll", "GetFileAttributesExA", (void*)k_gfxa, (void**)&a_gfxa)
              + iat("kernel32.dll", "FindFirstFileW", (void*)k_fffw, (void**)&a_fffw) + iat("kernel32.dll", "FindFirstFileA", (void*)k_fffa, (void**)&a_fffa)
              + iat("api-ms-win-crt-stdio-l1-1-0.dll", "_wfopen", (void*)k_wfopen, (void**)&a_wfopen) + iat("api-ms-win-crt-stdio-l1-1-0.dll", "fopen", (void*)k_fopen, (void**)&a_fopen);
        gunluk("kancalar 10 (menu sinyali): dosya sorgulari %d/8%s", n, ""); }
    gunluk("kancalar 3: CreateFileW=%d CreateFileA=%d", hw, ha);
    gunluk("kancalar 2: D3D11CreateDevice=%d createStream=%d createSound=%d", d11, ak, se);
    iat("user32.dll", "GetAsyncKeyState", (void*)k_gaks, (void**)&a_gaks); iat("user32.dll", "GetKeyState", (void*)k_gks, (void**)&a_gks);
    iat("user32.dll", "SetCursorPos", (void*)k_scp, (void**)&a_scp); iat("user32.dll", "GetCursorPos", (void*)k_gcp, (void**)&a_gcp);
    iat("user32.dll", "ClipCursor", (void*)k_clip, (void**)&a_clip);
    bool pw = iat("user32.dll", "PeekMessageW", (void*)k_pmw, (void**)&a_pmw), pa = iat("user32.dll", "PeekMessageA", (void*)k_pma, (void**)&a_pma);
    gunluk("kancalar 6: PeekMessageW=%d PeekMessageA=%d", pw, pa);
    bool kd = iat("fmodex.dll", "?setPaused@Channel@FMOD@@QAG?AW4FMOD_RESULT@@_N@Z", (void*)k_kanal_dur, (void**)&a_kanal_dur);
    gunluk("kancalar 7: Channel::setPaused=%d (menu isareti)", kd);
    if (!g_epic_dil.empty()) {                      // yalnız Epic'te (ya da ini'de epic_dil yazılıysa); komut satırının kendisi günlüğe yazılmaz
        bool gca = iat("kernel32.dll", "GetCommandLineA", (void*)k_gcla, (void**)&a_gcla);
        gunluk("epic dil yonlendirmesi: %s (GetCommandLineA=%d)", g_epic_dil.c_str(), gca);
    }
    // Oyunun kestiği sesin bitiş anı tam bilinsin: yarım saniyelik yoklamaya kalınca başında kesilen kısa söz çalmış
    // sayılabiliyordu
    bool st = iat("fmodex.dll", "?stop@Channel@FMOD@@QAG?AW4FMOD_RESULT@@XZ", (void*)k_oyun_stop, (void**)&a_oyun_stop); gunluk("kancalar 8: Channel::stop=%d", st);
    {                                               // VİDEO
        bool bi = iat("bink2w32.dll", "_BinkSetSoundTrack@8", (void*)k_bink_iz, (void**)&a_bink_iz), ba = iat("bink2w32.dll", "_BinkOpen@8", (void*)k_bink_ac, (void**)&a_bink_ac),
             bk = iat("bink2w32.dll", "_BinkClose@4", (void*)k_bink_kapa, (void**)&a_bink_kapa), bd = iat("bink2w32.dll", "_BinkPause@8", (void*)k_bink_dur, (void**)&a_bink_dur);
        gunluk("kancalar 9 (video): BinkSetSoundTrack=%d BinkOpen=%d BinkClose=%d BinkPause=%d", bi, ba, bk, bd);
    } iat("user32.dll", "RegisterRawInputDevices", (void*)k_rrid, (void**)&a_rrid);
    gunluk("kancalar: playSound=%d getName=%d fabrika1=%d fabrika=%d", p, f_ad != nullptr, d1, d0);
    g_cal_olay = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HANDLE h = CreateThread(nullptr, 0, yardimci, nullptr, 0, nullptr); if (h) CloseHandle(h);
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD n, void*) {
    if (n == DLL_PROCESS_ATTACH) { g_ben = h; DisableThreadLibraryCalls(h); kur(); }
    else if (n == DLL_PROCESS_DETACH && !g_veri.empty()) kuyrugu_yaz(false);
    return TRUE;
}
