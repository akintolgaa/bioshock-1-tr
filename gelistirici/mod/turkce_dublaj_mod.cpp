// =============================================================================
// turkce_dublaj_mod.cpp — BioShock Remastered Türkçe dublaj GERİ BİLDİRİM MODU (DINPUT8.dll vekili, 32 bit)
// =============================================================================
// Dublajla oynamak için GEREKMEZ (ses paketi yeter); yardım etmek isteyen oyuncu ekler.
//   - Oyun akarken işaret tuşu (varsayılan Tab, ayarlanır): o an çalan ya da az önce biten repliği "sorunlu" işaretler;
//     3 sn içinde aynı tuşa yeniden basmak işareti geri alır.
//   - Oyunun Esc menüsü açıkken sağda son dinlenen replikler: Türkçesini / İngilizcesini çal, [✓|×] durum düğmesi, Gönder.
//     Tab ile fare listeye geçer; Tab / Esc oyunun menüsüne geri verir. Oyunu kendimiz DURDURMAYIZ (menüde zaten durur).
//   - Ayrıntılı panel: duyulan replikler (ve spoiler uyarılı "Bütün replikler"), işaret koy/kaldır, isteğe bağlı sorun
//     etiketi, yanlış okunan kelime, açıklama / çeviri önerisi.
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
static const char* MOD_SURUM = "0.5";               // raporla gider (hangi mod sürümü gönderdi)
static const char* OYUN = "bs1";                    // raporla gider (sunucu oyunları ayırır)

// ── 0) ORTAK DURUM ───────────────────────────────────────────────────────────────────────────────────────────
static HMODULE       g_ben;                         // bizim DLL
static std::wstring  g_veri;                        // veri klasörü (sonda \); boşsa mod kapalı
static bool          g_sina = false;                // sınama programı altında mı: ses çalınmaz, yalnız günlüğe yazılır
static volatile LONG g_acik = 0;                    // pencere açık mı
// MENÜDE FARE BİZDE: oyun menü imlecini Windows imlecinden değil farenin ham hareketinden kendisi hesaplıyor → oyunun
// imleciyle bizim satırlara tıklanamaz, taklidi de her oyuncunun ayarında tutmaz. Çözüm: Esc menüsünde Tab → fare/klavye
// bize geçer (oyun boş giriş görür, imleci donar), imleci biz çizeriz; Tab / Esc → oyunun menüsüne geri verilir.
static volatile LONG g_menu_fare = 0, g_menu_fare_birak = 0;
#define BIZDE (g_acik || g_menu_fare)               // giriş bizde mi (panel ya da menü katmanı)
static HWND          g_pencere;                     // oyun penceresi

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

// ── 1) VERİ: satır listesi (satirlar.tsv, ses paketiyle gelir) + kararlar ──────────────────────────────────────
struct Surum { int no = 0; std::string dosya, engel, metin; bool secili = false; float sure = 0; };
struct Satir {
    std::string ses, konusan, en_wav, tr, en; int kurulu = 0;        // kurulu: oyundaki Türkçe sürüm (0 = yok)
    std::vector<Surum> surumler;
};
struct Rapor {                                      // bir sürüm için oyuncunun hükmü
    bool isaret = false, iyi = false;               // iyi: dinlendi, sorun yok diye gönderildi
    std::set<std::string> etiket, kelime; std::string notu;
    bool sorunlu() const { return isaret || !etiket.empty() || !kelime.empty(); }
};
static SRWLOCK g_vk = SRWLOCK_INIT;                 // g_satir / g_dizin kilidi (kararlar yalnız çizim iş parçacığında)
static std::vector<Satir> g_satir;
static std::unordered_map<std::string, int> g_dizin; // küçük harfli ses adı → g_satir sırası
static std::map<std::string, Rapor> g_rapor;        // "ses|sürüm" → son rapor
static FILETIME g_liste_zaman{};
static volatile LONG g_liste_hazir = 0;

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
    DWORD n = GetFileSize(h, nullptr), y = 0; if (n == INVALID_FILE_SIZE || n > (256u << 20)) n = 0;   // hata / dev dosya: boş say (bellek ayıramayıp oyunu düşürmesin)
    ic.resize(n); if (n) ReadFile(h, &ic[0], n, &y, nullptr);
    if (z) GetFileTime(h, nullptr, nullptr, z);
    CloseHandle(h);
    if (ic.size() >= 3 && (uint8_t)ic[0] == 0xEF) ic.erase(0, 3);
    return y == n;
}
// satirlar.tsv: S⇥ses⇥konuşan⇥kurulu⇥en_wav⇥tr⇥en   ve ardından o sesin sürümleri
//               V⇥sürüm⇥dosya⇥puan⇥tohum⇥uygun⇥engel⇥seçili⇥süre⇥okunan metin   (puan/tohum/uygun bu modda kullanılmaz)
// en_wav / dosya: bir WAV yolu ya da "fsb:<oyuna göre banka yolu>#<alt ses sırası>" (bkz. 3a).
static void liste_oku() {
    std::string ic; FILETIME z{};
    if (!oku(g_veri + L"satirlar.tsv", ic, &z)) { gunluk("satirlar.tsv okunamadi (hata %lu)", GetLastError()); return; }
    std::vector<Satir> s; std::unordered_map<std::string, int> d;
    for (std::string& l : bol(ic, '\n')) {
        satir_sonu(l);
        auto p = bol(l, '\t');
        if (p[0] == "S" && p.size() >= 7) {
            Satir x; x.ses = p[1]; x.konusan = p[2]; x.kurulu = atoi(p[3].c_str()); x.en_wav = p[4]; x.tr = p[5]; x.en = p[6];
            d[kucuk(x.ses)] = (int)s.size(); s.push_back(x);
        } else if (p[0] == "V" && p.size() >= 10 && !s.empty()) {
            Surum v; v.no = atoi(p[1].c_str()); v.dosya = p[2]; v.engel = p[6];
            v.secili = p[7] == "1"; v.sure = (float)atof(p[8].c_str()); v.metin = p[9]; s.back().surumler.push_back(v);
        }
    }
    size_t n = s.size();
    AcquireSRWLockExclusive(&g_vk); g_satir.swap(s); g_dizin.swap(d); g_liste_zaman = z; ReleaseSRWLockExclusive(&g_vk);
    gunluk("satir listesi: %u ses", (unsigned)n);
}
static void liste_degistiyse_oku() {                // pencere açılırken: liste dışarıda yenilendiyse tazele
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (GetFileAttributesExW((g_veri + L"satirlar.tsv").c_str(), GetFileExInfoStandard, &a) && CompareFileTime(&a.ftLastWriteTime, &g_liste_zaman)) liste_oku();
}
// kararlar.tsv: zaman⇥ses⇥tür⇥sürüm⇥etiketler(|)⇥kelimeler(|)⇥not⇥puan — yalnız eklenir, SON satır geçerli.
// tür: isaret / isaret_geri (işaret tuşu ya da [✓|×] düğmesi) · rapor (etiket+kelime+notun TAM hali)
//      · iyi (dinlendi, işaretlenmedi → "Gönder"de yazılır). Son sütun (puan) biçim uyumu için hep 0.
static std::string anahtar(const std::string& ses, int surum) { return kucuk(ses) + "|" + std::to_string(surum); }
static void karar_uygula(const std::vector<std::string>& p) {
    if (p.size() < 4) return;
    const std::string &ses = p[1], &tur = p[2]; int v = atoi(p[3].c_str());
    if (tur != "isaret" && tur != "isaret_geri" && tur != "iyi" && tur != "rapor") return;   // başka türleri bu mod yazmaz
    Rapor& r = g_rapor[anahtar(ses, v)];
    if (tur == "isaret" || tur == "isaret_geri") { r.isaret = tur == "isaret"; if (r.isaret) r.iyi = false; return; }
    if (tur == "iyi") { r.iyi = true; return; }
    r.etiket.clear(); r.kelime.clear(); r.notu.clear();                     // rapor
    if (p.size() > 4) for (auto& e : bol(p[4], '|')) if (!e.empty()) r.etiket.insert(e);
    if (p.size() > 5) for (auto& e : bol(p[5], '|')) if (!e.empty()) r.kelime.insert(e);
    if (p.size() > 6) r.notu = p[6];
}
static void kararlar_oku() {
    std::string ic; if (!oku(g_veri + L"kararlar.tsv", ic)) return;
    int n = 0;
    for (std::string& l : bol(ic, '\n')) { satir_sonu(l); auto p = bol(l, '\t'); if (p.size() >= 4) { karar_uygula(p); n++; } }
    gunluk("onceki kararlar: %d", n);
}
static int etkin_surum(const Satir& s) {            // listede "seçili" işaretli sürüm (0 = Türkçe sürüm yok)
    for (auto& v : s.surumler) if (v.secili) return v.no;
    return 0;
}
static const Surum* surum_bul(const Satir& s, int no) { for (auto& v : s.surumler) if (v.no == no) return &v; return nullptr; }
static int oyundaki(const Satir& s) { return s.kurulu; }     // oyunda duyulan sürüm: kurulu ses paketindeki
static std::string g_durum;                         // pencerenin altındaki durum satırı
static bool karar_yaz(const std::string& ses, const char* tur, int surum, const std::string& et = "", const std::string& ke = "", std::string notu = "") {
    for (char& c : notu) if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    char d[40]; damga(d); d[19] = 0;
    std::string s = std::string(d) + "\t" + ses + "\t" + tur + "\t" + std::to_string(surum) + "\t" + et + "\t" + ke + "\t" + notu + "\t0";
    if (!ekle(L"kararlar.tsv", s + "\n")) { g_durum = "KAYDEDİLEMEDİ: kararlar.tsv yazılamıyor"; gunluk("HATA karar yazilamadi"); return false; }
    karar_uygula(bol(s, '\t')); return true;
}

// ── 2) ÇALAN SESLER (FMOD) ────────────────────────────────────────────────────────────────────────────────────
// FMOD Ex'in C++ üye fonksiyonları __stdcall'dur (bezeli adda "QAG"): ilk parametre nesnenin kendisi → düz C gibi kancalanır.
typedef int (__stdcall *FnPlay)(void* sistem, int kanal, void* ses, bool bekle, void** cikis);
typedef int (__stdcall *FnAd)(void* ses, char* ad, int boy);
typedef int (__stdcall *FnBoy)(void* ses, unsigned* boy, unsigned birim);
static void* g_sistem = nullptr;                    // oyunun FMOD sistemi (ilk playSound'dan)
static FnPlay a_play; static FnAd f_ad; static FnBoy f_boy;
struct Calan { std::string ses; ULONGLONG an; int kez; unsigned ms; };   // ms: sesin uzunluğu (işaret tuşu: hâlâ çalıyor mu)
static SRWLOCK g_ck = SRWLOCK_INIT;
static std::deque<Calan> g_calan;                   // en yeni başta; aynı ses tekrar çalınca başa taşınır
static std::set<std::string> g_diger;               // listede olmayan sesler: her biri günlüğe bir kez
static volatile LONG g_play_say = 0;

static void calan_kaydet(void* ses) {
    char ad[256] = ""; unsigned ms = 0;
    if (!f_ad || f_ad(ses, ad, sizeof ad)) ad[0] = 0;
    ad[255] = 0;
    if (!ad[0]) return;
    AcquireSRWLockShared(&g_vk); bool bizde = g_dizin.count(kucuk(ad)) != 0; ReleaseSRWLockShared(&g_vk);
    if (!bizde && _strnicmp(ad, "vo_", 3)) {        // efekt/müzik: pencereye girmez, adı bir kez günlüğe
        AcquireSRWLockExclusive(&g_ck); bool yeni = g_diger.size() < 400 && g_diger.insert(ad).second; ReleaseSRWLockExclusive(&g_ck);
        if (yeni) gunluk("baska ses: %s", ad);
        return;
    }
    if (f_boy) f_boy(ses, &ms, 1 /*FMOD_TIMEUNIT_MS*/);
    AcquireSRWLockExclusive(&g_ck);
    int kez = 1;
    for (auto i = g_calan.begin(); i != g_calan.end(); ++i) if (!_stricmp(i->ses.c_str(), ad)) { kez = i->kez + 1; g_calan.erase(i); break; }
    g_calan.push_front({ad, GetTickCount64(), kez, ms}); if (g_calan.size() > 200) g_calan.pop_back();
    ReleaseSRWLockExclusive(&g_ck);
}
// FMOD_LOWMEM (0x08000000): oyun sesleri "az bellek" kipinde açıyor; o kipte FMOD ses adlarını ATIYOR, getName "(null)" dönüyor.
// Bayrağı yalnız AKIŞLARDAN (createStream: konuşma/müzik) kaldırırız; efektler aynı kalır.
typedef int (__stdcall *FnAc)(void* sistem, const char* ad, unsigned kip, void* ek, void** cikis);
static FnAc a_akis, a_ses; static volatile LONG g_ac_say = 0;
static void ac_gunluk(const char* ne, const char* ad, unsigned kip, int r) {   // ilk 60 açılış günlüğe (ad yalnız dosya adıysa)
    if (InterlockedIncrement(&g_ac_say) > 60) return;
    gunluk("%s: kip 0x%08x sonuc %d ad %s", ne, kip, r, !ad ? "(yok)" : (kip & 0x10000800) ? "(bellekten)" : ad);   // OPENMEMORY | OPENMEMORY_POINT
}
static int __stdcall k_akis(void* s, const char* ad, unsigned kip, void* ek, void** c) {
    int r = a_akis(s, ad, kip & ~0x08000000u, ek, c);
    __try { ac_gunluk("akis", ad, kip, r); } __except (EXCEPTION_EXECUTE_HANDLER) {} return r;
}
static int __stdcall k_ses(void* s, const char* ad, unsigned kip, void* ek, void** c) {
    unsigned k = (kip & 0x80) ? kip & ~0x08000000u : kip;          // 0x80 = FMOD_CREATESTREAM
    int r = a_ses(s, ad, k, ek, c);
    __try { if (kip & 0x80) ac_gunluk("ses(akis)", ad, kip, r); } __except (EXCEPTION_EXECUTE_HANDLER) {} return r;
}
typedef int (__stdcall *FnBirak)(void* ses); typedef int (__stdcall *FnCaliyor)(void* kanal, bool* c);
static FnBirak f_birak; static FnCaliyor f_caliyor;
// MENÜ İŞARETİ: Esc menüsü açılınca oyun o an çalan BÜTÜN ses kanallarını Channel::setPaused(true) ile duraklatır, menüden
// çıkınca setPaused(false) ile açar. Oyun her yeni sesi FMOD'un olağan deseniyle çalar (duraklatılmış başlat → setPaused(false));
// bu yüzden SAYI değil, oyunun kendisinin şu an duraklattığı kanal KÜMESİ tutulur: true ekler, false çıkarır, playSound'un
// döndürdüğü (yeniden kullanılan) kanal çıkarılır. Odak kaybında ve ara sahne başında da oyun aynısını yapar → menü kuralında
// ayrıca Esc / Start basılmış olması aranır (bkz. kare()).
typedef int (__stdcall *FnKanalDur)(void* kanal, bool dur);
static FnKanalDur a_kanal_dur; static SRWLOCK g_dk = SRWLOCK_INIT; static std::set<void*> g_duraklatilan; static volatile LONG g_dur_adet = 0;
static void dur_kumesi(void* k, bool d) {
    AcquireSRWLockExclusive(&g_dk); if (d) g_duraklatilan.insert(k); else g_duraklatilan.erase(k); LONG n = (LONG)g_duraklatilan.size(); ReleaseSRWLockExclusive(&g_dk);
    InterlockedExchange(&g_dur_adet, n);
}
static int __stdcall k_kanal_dur(void* k, bool d) { int r = a_kanal_dur(k, d); if (!r && k) dur_kumesi(k, d); return r; }
static void ses_teshis_adimi() {                    // yardımcı iş parçacığı: duraklatılmış kanal sayısı değişince (500 ms'de bir bakar) yaz
    static ULONGLONG t = 0; static LONG son = 0; ULONGLONG su = GetTickCount64(); if (su - t < 500) return; t = su;
    // Oyun duraklatılmış bir kanalı setPaused(false) demeden durdurup bırakırsa (menüden kayıt yükleme / ana menüye dönüş) tutamaç
    // kümede kalır, sayı sıfırlanmaz, menü açık sanılır. FMOD geçersiz tutamaçta hata döner → o tutamaç kümeden ayıklanır.
    if (g_dur_adet > 0 && f_caliyor) {
        std::vector<void*> k; AcquireSRWLockShared(&g_dk); k.assign(g_duraklatilan.begin(), g_duraklatilan.end()); ReleaseSRWLockShared(&g_dk);
        for (void* x : k) { bool c = false; if (f_caliyor(x, &c)) dur_kumesi(x, false); }
    }
    LONG n = g_dur_adet; if (n != son) { gunluk("oyunun duraklattigi ses kanali: %ld", n); son = n; }
}
static int __stdcall k_play(void* s, int k, void* ses, bool bekle, void** c) {
    g_sistem = s; void* kanal = nullptr; if (!c) c = &kanal;
    int r = a_play(s, k, ses, bekle, c);
    if (!r && *c && a_kanal_dur) dur_kumesi(*c, false);  // aynı kanal tutamacı yeni sese verildi: eski "duraklatılmış" kaydı geçersiz
    if (InterlockedIncrement(&g_play_say) == 1) gunluk("ilk playSound (sonuc %d)", r);
    if (!r && ses) __try { calan_kaydet(ses); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return r;
}

// ── 3a) OYUNUN BANKASINDAN ÇALMA ──────────────────────────────────────────────────────────────────────────────
// Modla WAV gelmez (yüzlerce sesin WAV'ı çok büyük) → satirlar.tsv'de yol "fsb:<oyuna göre yol>#<alt ses sırası>" biçiminde:
// Türkçesi kurulu dublajın .ita_fsb bankasından, İngilizcesi oyunun kendi .fsb bankasından (iki bankada alt seslerin adı ve
// SIRASI aynı). Oyunun FMOD'u ile çalınır: System::createStream (asıl, kancasız) → Sound::getSubSound(sıra) → System::playSound
// (asıl: bizim k_play kancasına girmez).
typedef int (__stdcall *FnAlt)(void* ses, int sira, void** alt);
typedef int (__stdcall *FnKanalStop)(void* kanal);
static FnAlt f_alt; static FnKanalStop f_kanal_stop;
static std::wstring g_oyun_kok;                     // oyunun klasörü (DLL Build\Final içinde → iki üst klasör), sonda ters bölü var
static void* g_fsb_ses = nullptr; static void* g_fsb_kanal = nullptr;   // yalnız yardımcı iş parçacığı dokunur
// ÇALIYOR GÖSTERGESİ: bankadan çalınan seste süre TAHMİN edilmez (başında sessizlik olan ses "çalmıyor" sanılmasın), FMOD'a
// sorulur (Channel::isPlaying, yardımcı iş parçacığı 200 ms'de bir); bitince 0 olur ve akış bırakılır.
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

// ── 3) KENDİ ÇALMAMIZ: banka ("fsb:") ya da WAV dosyası (WAV'ı Windows çalar, oyunun ses motoruna dokunmaz) ──────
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
static void gonderim_adimi();                       // aşağıda (6c): işaretleri sunucuya gönder
static DWORD WINAPI yardimci(void*) {               // dosya yazma + ses çalma + gönderim: oyunun iş parçacıkları hiç beklemez
    liste_oku(); kararlar_oku(); InterlockedExchange(&g_liste_hazir, 1);
    for (;;) {
        WaitForSingleObject(g_cal_olay, 200);
        gonderim_adimi();
        ses_teshis_adimi();
        std::wstring y; bool v; std::string cal_ad;
        AcquireSRWLockExclusive(&g_pk); v = g_cal_var; y.swap(g_cal_istek); cal_ad.swap(g_cal_ad_istek); g_cal_var = false; ReleaseSRWLockExclusive(&g_pk);
        if (!v && g_fsb_kanal && f_caliyor) { bool c = false; if (fsb_caliyor_mu(&c) || !c) fsb_durdur(); }   // bitti → gösterge söner, akış bırakılır
        if (v && !g_sina) fsb_durdur();             // her yeni istek (durdur dahil) önceki bankadan çalmayı keser
        if (v && y.compare(0, 4, L"fsb:") == 0) {   // oyunun kendi bankasından
            if (!g_sina) { PlaySoundW(nullptr, nullptr, 0); bool ok = fsb_cal(y.substr(4)); gunluk("cal (banka): %s %s", ok ? "tamam" : "HATA", cal_ad.c_str()); }
            v = false;
        }
        if (v) {
            bool dosya = y.empty() || GetFileAttributesW(y.c_str()) != INVALID_FILE_ATTRIBUTES; BOOL ok = TRUE;
            if (!g_sina) ok = y.empty() ? PlaySoundW(nullptr, nullptr, 0) : PlaySoundW(y.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
            if (!y.empty() || !ok) gunluk("cal: %s", ok && dosya ? "tamam" : "HATA (dosya yok / calinamadi)");
        }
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
// GECİKMELİ içe aktarma (delay-load): exe dxgi.dll'i ancak ilk çağrıda yükler; adresler ayrı bir tabloda (dizin 13) durur.
// BioShock dxgi'yi böyle alıyor → normal tabloda bulunamaz. Yalnız adresi değiştiririz; asıl fonksiyonu ilk çağrıda kendimiz
// yükleriz (DllMain içinde LoadLibrary yasak).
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
// Menü katmanı durumu (6d): g_menu = oyunun Esc menüsü açık; g_menu_sina = sınamada menü açıkmış gibi
static volatile bool g_menu = false, g_menu_sina = false;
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
struct DiTablo { void** vt; FnDurum durum; FnVeri veri; };
static DiTablo g_di[4]; static int g_di_say = 0; static FnAygit a_aygit;
static DiTablo* di_bul(void* n) { for (int i = 0; i < g_di_say; i++) if (g_di[i].vt == *(void***)n) return &g_di[i]; return nullptr; }
static HRESULT __stdcall k_durum(void* n, DWORD b, void* p) {
    HRESULT h = di_bul(n)->durum(n, b, p);
    if (BIZDE && SUCCEEDED(h) && p) memset(p, 0, b); return h;
}
static HRESULT __stdcall k_veri(void* n, DWORD b, void* p, DWORD* adet, DWORD f) {
    HRESULT h = di_bul(n)->veri(n, b, p, adet, f);
    if (BIZDE && SUCCEEDED(h) && adet) *adet = 0; return h;
}
static HRESULT __stdcall k_aygit(void* n, const GUID& g, void** c, void* u) {
    HRESULT h = a_aygit(n, g, c, u);
    if (SUCCEEDED(h) && c && *c && !di_bul(*c) && g_di_say < 4) {
        void** vt = *(void***)*c; g_di[g_di_say] = {vt, (FnDurum)vt[9], (FnVeri)vt[10]}; g_di_say++;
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
            olay(3, 0, 0, (int)a, true); return 0;                       // harfi oyunun TranslateMessage'i WM_CHAR olarak üretir
        case WM_KEYUP: case WM_SYSKEYUP: olay(3, 0, 0, (int)a, false); return 0;
        case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK: case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_XBUTTONDOWN: case WM_XBUTTONUP: return 0;
        case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(nullptr); return TRUE; } break;   // imleci pencere kendisi çizer
    }
    return g_unicode ? CallWindowProcW(a_wp, w, m, a, l) : CallWindowProcA(a_wp, w, m, a, l);
}
static bool g_yalniz_isaret = false;
static int g_isaret_tusu = VK_TAB; static std::string g_tus_adi = "Tab"; static volatile LONG g_isaret_iste = 0;   // iste: yalnız sınama
// İLETİ SÜZGECİ: oyunun klavye iletileri alt sınıfladığımız çizim penceresine değil başka bir pencereye gidebiliyor (panel açıkken
// basılan Esc oyuna kaçıyordu). Oyunun PeekMessage çağrısını kancalarız: panel açıkken klavye/fare iletisi oyuna ulaşmadan bize
// geçer (harf için TranslateMessage'ı biz çağırırız), oyun boş ileti (WM_NULL) görür.
static decltype(&PeekMessageW) a_pmw = PeekMessageW; static decltype(&PeekMessageA) a_pma = PeekMessageA;
static HWND g_klavye_penceresi = nullptr;           // oyunun klavye iletilerini alan pencere (günlük için)
static void ileti_suz(MSG* m, bool unicode) {
    UINT i = m->message;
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
                TranslateMessage(m); olay(3, 0, 0, (int)m->wParam, true); m->message = WM_NULL; return;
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
static bool g_son_sec = false;                      // pencere her açılışta EN SON çalan repliği seçili getirsin
static void notlari_yaz();                          // aşağıda: yazılmakta olan notları kaydet
static void fareyi_pencereye_kilitle() {            // panel açıkken fare oyun penceresinden çıkmasın (dışarı tıklama oyunu odaksız bırakır)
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
    if (!g_acik && g_menu_fare) { InterlockedExchange(&g_menu_fare, 0); if (!g_sina) a_scp(g_don.x, g_don.y); }   // menüden panele: fare zaten bizde, konumu panel yeniden saklar
    if (!g_acik) { a_gcp(&g_don); fareyi_pencereye_kilitle(); liste_degistiyse_oku(); g_son_sec = true; g_yalniz_isaret = false; InterlockedExchange(&g_acik, 1); }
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
// SORUN ETİKETİ: sorun seste mi metinde mi. Varsayılan BOŞ (seçilmezse boş kalır); ayrıntı (aksan, telaffuz, efekt yok …)
// açıklama alanına yazılır.
static const char* ETIKET[] = {"Dublaj sorunlu", "Metin sorunlu"};

static std::string g_secili;                        // penceredeki ses adı
static int g_surum = 0;                             // incelenen sürüm
static char g_ara[80] = "";
struct NotAlani { std::string ses; int surum; char y[400]; };
static std::map<std::string, NotAlani> g_notlar;    // açık not kutuları (yazarken bellekte; kutudan çıkınca / pencere kapanınca kaydedilir)

static void sec(const Satir& s) {
    g_secili = s.ses; g_surum = oyundaki(s) ? oyundaki(s) : etkin_surum(s);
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
static float satir_boyu() { return ImGui::GetTextLineHeight() * 2 + 10; }
static void satir_goster(const Satir& s, const char* on, int kimlik) {     // soldaki listenin iki satırlık bir öğesi
    ImGui::PushID(kimlik);
    if (ImGui::Selectable("##s", g_secili == s.ses, 0, ImVec2(0, satir_boyu()))) sec(s);
    iz("satir:" + s.ses);
    ImVec2 p = ImGui::GetItemRectMin(); auto* c = ImGui::GetWindowDrawList(); float x = p.x + 4;
    auto yaz = [&](const ImVec4& r, const std::string& t) { c->AddText(ImVec2(x, p.y + 2), ImGui::GetColorU32(r), t.c_str()); x += ImGui::CalcTextSize(t.c_str()).x + 10; };
    c->PushClipRect(p, ImGui::GetItemRectMax(), true);
    auto r = g_rapor.find(anahtar(s.ses, oyundaki(s) ? oyundaki(s) : etkin_surum(s)));
    bool isa = r != g_rapor.end() && r->second.isaret;
    if (isa) yaz(KIRMIZI, "×");                     // işaretli: kırmızı X (Latin-1'de var, yazı tipinde çıkar)
    if (*on) yaz(SOLUK, on);
    yaz(BEYAZ, s.konusan.empty() ? "?" : s.konusan);
    if (r != g_rapor.end()) {
        if (r->second.sorunlu()) yaz(KIRMIZI, "sorunlu"); else if (r->second.iyi) yaz(YESIL, "iyi, gönderildi");
        if (!r->second.notu.empty()) yaz(SOLUK, "açıklamalı");
    }
    c->AddText(ImVec2(p.x + 4, p.y + 5 + ImGui::GetTextLineHeight()), ImGui::GetColorU32(BEYAZ), kisalt(s.tr.empty() ? s.en : s.tr, 110).c_str());
    c->PopClipRect();
    ImGui::PopID();
}
static std::string birlestir(const std::set<std::string>& k) {
    std::string o; for (auto e : k) { for (char& c : e) if (c == '|' || c == '\t') c = '/'; o += (o.empty() ? "" : "|") + e; } return o;
}
static void rapor_kaydet(const std::string& ses, int surum, const Rapor& r) {     // her tıklama anında kaydedilir
    if (karar_yaz(ses, "rapor", surum, birlestir(r.etiket), birlestir(r.kelime), r.notu)) g_durum = "Kaydedildi";
}
static void not_yaz(NotAlani& n) {
    Rapor r = g_rapor[anahtar(n.ses, n.surum)]; std::string y = n.y; for (char& c : y) if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    if (y != r.notu) { r.notu = y; rapor_kaydet(n.ses, n.surum, r); }
}
static void notlari_yaz() { for (auto& n : g_notlar) not_yaz(n.second); g_notlar.clear(); }

// Ses kartı (oyunda duyulan sürüm): solda çal + "Sorunlu", sağda isteğe bağlı sorun etiketleri, altında açıklama.
static void ses_karti(const Satir& s, const Surum* x) {
    ImGui::PushID(1);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.10f, 0.11f, 0.14f, 1));
    ImGui::BeginChild("kart", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY);
    {
        std::string no = std::to_string(x->no); Rapor r = g_rapor[anahtar(s.ses, x->no)]; bool yaz = false, dosya = !x->dosya.empty();
        const ImGuiStyle& st = ImGui::GetStyle();
        float sol = ImGui::CalcTextSize("Çal× Sorunlu").x + st.FramePadding.x * 10 + st.ItemSpacing.x * 5 + 30;
        float x0 = ImGui::GetCursorPosX();
        ImGui::BeginGroup();                        // SOL: çal + sorunlu
        // çalarken düğme mavi + "Durdur", ikinci basış durdurur
        std::string pc = s.ses + "|tr|" + no; bool calan = simdi_caliyor() && g_panel_calan == pc;
        char ad[32]; strcpy(ad, calan ? "Durdur" : "Çal");
        ImGui::BeginDisabled(!dosya);
        if (calan) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.42f, 0.62f, 1));
        bool b = dugme(ad, "cal:" + no); if (calan) ImGui::PopStyleColor(); ImGui::EndDisabled();
        if (b) { g_surum = x->no; if (calan) cal("", 0); else { cal(x->dosya, x->sure, s.ses + "|tr"); g_panel_calan = pc; } }
        ImGui::SameLine();                          // SORUNLU: işaret tuşuyla oyunda konan işaretin aynısı
        ImGui::PushStyleColor(ImGuiCol_Button, r.isaret ? ImVec4(0.62f, 0.20f, 0.18f, 1) : ImVec4(0.18f, 0.20f, 0.25f, 1));
        bool sb = dugme(r.isaret ? "× Sorunlu" : "Sorunlu", "sorunlu:" + no); ImGui::PopStyleColor();
        if (sb && karar_yaz(s.ses, r.isaret ? "isaret_geri" : "isaret", x->no)) {
            g_surum = x->no; g_durum = r.isaret ? "İşaret kaldırıldı" : "Sorunlu olarak işaretlendi";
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
        // ALT: açıklama / çeviri önerisi (tam genişlik)
        std::string an = anahtar(s.ses, x->no); auto n = g_notlar.find(an);
        if (n == g_notlar.end()) { NotAlani y; y.ses = s.ses; y.surum = x->no; strncpy(y.y, r.notu.c_str(), sizeof y.y - 1); y.y[sizeof y.y - 1] = 0; n = g_notlar.emplace(an, y).first; }
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##not", "ayrıntı ya da öneri: aksan, telaffuz, efekt olmamış, doğru çeviri … (isteğe bağlı)", n->second.y, sizeof n->second.y); iz("not:" + no);
        bool nbitti = ImGui::IsItemDeactivatedAfterEdit();
        if (yaz) rapor_kaydet(s.ses, x->no, r);
        if (nbitti) not_yaz(n->second);
    }
    ImGui::EndChild(); ImGui::PopStyleColor(); ImGui::PopID();
}
static void ayrinti(const Satir& s) {
    ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted(s.konusan.empty() ? "Konuşan bilinmiyor" : s.konusan.c_str());
    if (!s.en_wav.empty()) {
        ImGui::SameLine(); bool calan = simdi_caliyor() && g_panel_calan == s.ses + "|en";
        if (calan) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.42f, 0.62f, 1));
        bool b = dugme(calan ? "İngilizcesini durdur" : "İngilizcesini çal", "en"); if (calan) ImGui::PopStyleColor();
        if (b) { if (calan) cal("", 0); else { cal(s.en_wav, 60, s.ses + "|en"); g_panel_calan = s.ses + "|en"; } }
    }
    ImGui::SameLine(); if (dugme("Durdur", "dur")) cal("", 0);
    const Surum* v = surum_bul(s, g_surum);
    // ── metin: kelimeye basınca, kartın sesinde yanlış okunan kelime olarak işaretlenir ──
    const std::string& m = v && !v->metin.empty() ? v->metin : s.tr; Rapor r; if (v) r = g_rapor[anahtar(s.ses, v->no)];
    if (v) soluk("Yanlış okunan kelimeye bas, kırmızı olsun (isteğe bağlı):");
    float sag = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x, bosluk = ImGui::CalcTextSize(" ").x; int k = 0;
    for (auto& w : bol(m, ' ')) {
        if (w.empty()) continue;
        ImVec2 b = ImGui::CalcTextSize(w.c_str());
        if (k) { ImGui::SameLine(0, bosluk); if (ImGui::GetCursorScreenPos().x + b.x > sag) ImGui::NewLine(); }
        std::string an = std::to_string(k) + ":" + w; ImGui::PushID(k);
        ImVec2 p = ImGui::GetCursorScreenPos(); bool bas = ImGui::InvisibleButton("k", b), ust = ImGui::IsItemHovered(); iz("kelime:" + std::to_string(k)); k++;
        for (char& c : an) if (c == '|' || c == '\t') c = '/';
        bool isaret = r.kelime.count(an) != 0;
        if (bas && v) { if (isaret) r.kelime.erase(an); else r.kelime.insert(an); rapor_kaydet(s.ses, v->no, r); }
        auto* c = ImGui::GetWindowDrawList(); c->AddText(p, ImGui::GetColorU32(isaret ? KIRMIZI : BEYAZ), w.c_str());
        if (isaret || (ust && v)) c->AddLine(ImVec2(p.x, p.y + b.y), ImVec2(p.x + b.x, p.y + b.y), ImGui::GetColorU32(isaret ? KIRMIZI : SOLUK), 2);
        ImGui::PopID();
    }
    if (v && v->engel == "eski_metin") soluk("Altyazı artık şöyle: %s", s.tr.c_str());   // ses, altyazının eski metniyle okunmuş
    soluk("%s", s.en.c_str());
    // ── tek kart: oyunda duyulan sürüm ──
    if (v) ses_karti(s, v); else soluk("Bu replik oyunda Türkçe çalmıyor.");
}
static void gonderim_satiri();                      // aşağıda (6c)
static void ciz() {
    ImVec2 e = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos(ImVec2(e.x * 0.06f, e.y * 0.06f), ImGuiCond_Once); ImGui::SetNextWindowSize(ImVec2(e.x * 0.88f, e.y * 0.86f), ImGuiCond_Once);
    // Oyun penceresi sonradan küçülürse panel taşmasın: boyut HER KAREDE ekranla sınırlanır, konum da Begin'den sonra içeri çekilir.
    ImGui::SetNextWindowSizeConstraints(ImVec2(std::min(420.f, e.x * 0.9f), std::min(300.f, e.y * 0.9f)), ImVec2(e.x * 0.98f, e.y * 0.96f));
    bool acik = true;
    if (ImGui::Begin("Türkçe dublaj geri bildirimi  (Esc: menüye dön)", &acik, ImGuiWindowFlags_NoCollapse)) {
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
                        soluk("%s  %s (listede yok%s)", on, c.ses.c_str(), _strnicmp(c.ses.c_str(), "vo_", 3) ? "" : ", İngilizce çalar");
                        continue;
                    }
                    const Satir& s = g_satir[i->second];
                    if (g_yalniz_isaret) { auto q = g_rapor.find(anahtar(s.ses, oyundaki(s) ? oyundaki(s) : etkin_surum(s))); if (q == g_rapor.end() || !q->second.sorunlu()) continue; }
                    if (g_secili.empty() || g_son_sec) { sec(s); g_son_sec = false; }
                    satir_goster(s, on, k++);
                }
                if (son.empty()) soluk("Henüz replik çalmadı.");
                ImGui::EndChild(); ImGui::EndTabItem();
            }
            // BÜTÜN REPLİKLER: üstte spoiler uyarısı (oyuncu henüz duymadığı replikleri de görür).
            bool tum = ImGui::BeginTabItem("Bütün replikler"); iz("tum");
            if (tum) {
                ImGui::TextColored(SARI, "Dikkat: henüz duymadığın replikler de burada, sonrasının sürprizini bozabilir.");
                ImGui::SetNextItemWidth(-1); ImGui::InputTextWithHint("##ara", "ara: kişi, kelime ya da ses adı", g_ara, sizeof g_ara); iz("ara");
                ImGui::BeginChild("l2");
                static std::vector<int> bulunan; static std::string onceki = "\x01"; static size_t adet = 0; std::string a = kucuk(g_ara);
                if (a != onceki || adet != g_satir.size()) {
                    onceki = a; adet = g_satir.size(); bulunan.clear();
                    for (int i = 0; i < (int)adet; i++) { auto& s = g_satir[i]; if (a.empty() || kucuk(s.ses + " " + s.konusan + " " + s.tr + " " + s.en).find(a) != std::string::npos) bulunan.push_back(i); }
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
        if (g_caliyor && (g_cal_banka ? (g_fsb_caliyor != 0 || GetTickCount64() - g_cal_an < 800) : GetTickCount64() < g_caliyor_bitis)) ImGui::TextColored(YESIL, "Çalıyor");
        else soluk("%s", g_durum.empty() ? "Kararlar hemen kaydedilir. Esc: oyunun menüsüne dön." : g_durum.c_str());
        gonderim_satiri();                          // adres varsa: bekleyen / gönderilen + "Hepsini gönder"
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
static void girisi_ver() {                          // fare konumu/düğmesi doğrudan Windows'tan; tekerlek ve yazı k_wp kuyruğundan
    ImGuiIO& io = ImGui::GetIO(); RECT r{}; POINT p{}; GetClientRect(g_pencere, &r); a_gcp(&p); ScreenToClient(g_pencere, &p);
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
// ROZET: oyunun ilk 30 sn'sinde sol üstte küçük yazı (mod çalışıyor, tuşlar). Yayın yapan oyuncunun ekranında sürekli durmasın.
// Tuş adları klavye tuşu gibi sarı kutuda (göze çarpsın), öteki yazı beyaz.
static ULONGLONG g_ilk_kare = 0;
static void rozet() {
    if (GetTickCount64() - g_ilk_kare > 30000) return;
    auto* c = ImGui::GetForegroundDrawList(); float p = ImGui::GetFontSize() * 0.4f, px = p * 0.9f, py = p * 0.25f;
    struct Parca { std::string t; bool tus; };
    const Parca parca[] = {{"Türkçe dublaj geri bildirimi:   bozuk sesi işaretle ", false}, {g_tus_adi, true}, {"     liste: ", false}, {"Esc", true}, {" menüsünde", false}};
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
// ── 6b) İŞARET TUŞU: savaş anında tek tuşla işaretle, sonra panelde kontrol et ──────────────────────────────────────
// Tab (ini: isaret_tusu=) → o an çalan ya da son 5 sn içinde biten replik "sorunlu" işaretlenir. Oyun durmaz, menü açılmaz.
// Aynı repliğe 3 sn içinde tekrar basmak işareti geri alır (yanlış basma). Altyazının üstünde 3 sn kırmızı X + replik metni.
// Oyunda Türkçesi olmayan (İngilizce çalan) replik işaretlenmez; yalnız bildirim çıkar.
struct IsaretBildirim { std::string ses, baslik, metin; bool kaldirildi = false; ULONGLONG an = 0; };
static IsaretBildirim g_ib;                          // son işaret bildirimi (yalnız çizim iş parçacığı)
static void isaretle() {
    AcquireSRWLockShared(&g_ck); Calan c = g_calan.empty() ? Calan{"", 0, 0, 0} : g_calan.front(); ReleaseSRWLockShared(&g_ck);
    ULONGLONG su = GetTickCount64(); IsaretBildirim b; b.an = su;
    std::string ses, metin; int v = 0; bool bulundu = false;
    if (!c.ses.empty() && su <= c.an + c.ms + 5000) {
        AcquireSRWLockShared(&g_vk); auto i = g_dizin.find(kucuk(c.ses));
        if (i != g_dizin.end()) { const Satir& s = g_satir[i->second]; v = oyundaki(s); ses = s.ses; metin = s.tr.empty() ? s.en : s.tr; bulundu = true; }
        ReleaseSRWLockShared(&g_vk);
    }
    if (!bulundu) { b.baslik = "Şu an işaretlenecek replik yok"; g_ib = b; gunluk("isaret: replik yok"); return; }
    // Türkçesi kurulu olmayan replikte sürüm 0 olur: işaret hiçbir kartta görünmez, kaldırılamaz, sunucuya anlamsız satır gider
    if (!v) { b.baslik = "Bu replik henüz Türkçe değil (İngilizce çalıyor)"; b.metin = metin; g_ib = b; gunluk("isaret: Turkcesi yok %s", ses.c_str()); return; }
    bool vardi = g_rapor[anahtar(ses, v)].isaret;
    bool geri = vardi && g_ib.ses == ses && !g_ib.kaldirildi && su - g_ib.an < 3000;
    b.ses = ses; b.metin = metin;
    if (vardi && !geri) { b.baslik = "Zaten işaretli  (" + g_tus_adi + ": geri al)"; g_ib = b; return; }
    if (!karar_yaz(ses, geri ? "isaret_geri" : "isaret", v)) { b.baslik = "KAYDEDİLEMEDİ"; g_ib = b; return; }
    b.kaldirildi = geri; b.baslik = geri ? "İşaret kaldırıldı" : "Sorunlu olarak işaretlendi  (" + g_tus_adi + ": geri al)";
    g_ib = b; gunluk("isaret%s: %s v%03d", geri ? " geri" : "", ses.c_str(), v);
}
static void isaret_ciz() {                          // altyazının biraz üstü, ortada
    ULONGLONG su = GetTickCount64(); if (!g_ib.an || su - g_ib.an > 3000) return;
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

// ── 6c) GÖNDERİM: mod işaretleri kendisi gönderir, oyuncu dosya yüklemez ──────────────────────────────────────────
// ini: gonder=<adres>. Adres yoksa HİÇBİR ŞEY gönderilmez.
// kararlar.tsv yalnız eklenir → gönderim = "nereye kadar gönderildi" sayacı (gonderildi.txt, bayt). Bir satır ancak
// BEKLEME kadar eskiyince gider (savaşta yanlış işareti panelden kaldırma fırsatı); "Gönder" / "Hepsini gönder" beklemeyi atlar.
// Giden: oyun, oyuncu numarası (rastgele, oyuncu.txt), mod sürümü, paket adı + isaret / isaret_geri / rapor / iyi satırları.
// Ad, hesap, makine bilgisi YOK.
static std::wstring g_adres; static std::string g_oyuncu, g_paket = "?"; static const int BEKLEME_SN = 600;
static volatile LONG g_simdi = 0, g_bekleyen = 0, g_gonderilen = 0, g_gonder_hata = 0;
// Sayaç önce geçici dosyaya yazılır, sonra gonderildi.txt'nin yerine taşınır: yazma yarıda kalırsa (oyun kapanırsa) eski sayaç
// silinmiş olmaz (sayaç kaybolursa bütün satırlar yeniden gönderilirdi).
static void gonderildi_yaz(const std::string& deger) {
    DeleteFileW((g_veri + L"gonderildi.tmp").c_str()); ekle(L"gonderildi.tmp", deger);
    MoveFileExW((g_veri + L"gonderildi.tmp").c_str(), (g_veri + L"gonderildi.txt").c_str(), MOVEFILE_REPLACE_EXISTING);
}
static volatile LONG g_son_alinan = -1, g_son_red = 0;   // son gönderimde sunucunun aldığı / reddettiği satır (-1: bilinmiyor)
static ULONGLONG zaman_sn(const std::string& d) {   // "YYYY-MM-DD HH:MM:SS" (yerel) → saniye
    SYSTEMTIME t{}; if (sscanf(d.c_str(), "%hu-%hu-%hu %hu:%hu:%hu", &t.wYear, &t.wMonth, &t.wDay, &t.wHour, &t.wMinute, &t.wSecond) != 6) return 0;
    FILETIME f; if (!SystemTimeToFileTime(&t, &f)) return 0; return (((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime) / 10000000ULL;
}
static ULONGLONG simdi_sn() { SYSTEMTIME t; GetLocalTime(&t); FILETIME f; SystemTimeToFileTime(&t, &f); return (((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime) / 10000000ULL; }
static bool post(const std::string& govde) {        // WinHTTP: https POST, text/plain. 200 ya da 302 (yönlendirme) = alındı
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
            if (k == 200) {   // sunucu reddettiği satırlar için de 200 döner; yanıtın içi okunur (alinan/reddedilen/nedenler)
                std::string y; DWORD var = 0;
                while (WinHttpQueryDataAvailable(q, &var) && var && y.size() < 4096) { std::string p(var, 0); DWORD o2 = 0; if (!WinHttpReadData(q, &p[0], var, &o2) || !o2) break; y.append(p.data(), o2); }
                size_t a = y.find("\"alinan\":"), r = y.find("\"reddedilen\":"), n = y.find("\"nedenler\":");
                LONG al = a == std::string::npos ? -1 : atol(y.c_str() + a + 9), red = r == std::string::npos ? 0 : atol(y.c_str() + r + 13);
                InterlockedExchange(&g_son_alinan, al); InterlockedExchange(&g_son_red, red);
                if (red > 0) { std::string ned = n == std::string::npos ? "?" : y.substr(n + 11, std::min<size_t>(120, y.size() - n - 11)); gunluk("gonderim: sunucu %ld satir aldi, %ld satir REDDETTI %s", al, red, ned.c_str()); }
            }
        } else gunluk("gonderim: baglanti hatasi %lu", GetLastError());
        WinHttpCloseHandle(q);
    }
    if (b) WinHttpCloseHandle(b); if (o) WinHttpCloseHandle(o); return ok;
}
static void gonderim_adimi() {                      // yardımcı iş parçacığı: her 200 ms çağrılır, 60 sn'de bir (ya da "Gönder"de) bakar
    static ULONGLONG son = 0; ULONGLONG t = GetTickCount64(); bool hemen = InterlockedExchange(&g_simdi, 0) != 0;
    if (g_adres.empty() || (!hemen && t - son < 60000)) return;
    son = t;
    std::string ic, o; oku(g_veri + L"gonderildi.txt", o); size_t yer = (size_t)_strtoui64(o.c_str(), nullptr, 10);
    if (!oku(g_veri + L"kararlar.tsv", ic) || yer > ic.size()) { if (yer > ic.size()) yer = 0; else return; }
    std::string giden; size_t bitis = yer, b = yer; LONG bekleyen = 0; ULONGLONG su = simdi_sn(); bool dur = false;
    for (size_t n; (n = ic.find('\n', b)) != std::string::npos; b = n + 1) {
        std::string l = ic.substr(b, n - b); satir_sonu(l); auto p = bol(l, '\t'); if (p.size() < 4) { if (!dur) bitis = n + 1; continue; }
        if (p[2] != "isaret" && p[2] != "isaret_geri" && p[2] != "rapor" && p[2] != "iyi") { if (!dur) bitis = n + 1; continue; }   // başka türler gitmez
        if (dur || (!hemen && su < zaman_sn(p[0]) + BEKLEME_SN)) { dur = true; bekleyen++; continue; }   // sıra bozulmasın: ilk bekleyende dur
        giden += l + "\n"; bitis = n + 1;
    }
    InterlockedExchange(&g_bekleyen, bekleyen);
    if (giden.empty()) { if (bitis != yer) { gonderildi_yaz(std::to_string(bitis)); } return; }
    std::string govde = std::string("oyun\t") + OYUN + "\noyuncu\t" + g_oyuncu + "\nmod\t" + MOD_SURUM + "\npaket\t" + g_paket + "\n---\n" + giden;
    if (post(govde)) {
        gonderildi_yaz(std::to_string(bitis));
        LONG k = 0; for (char ch : giden) k += ch == '\n'; InterlockedExchangeAdd(&g_gonderilen, k); InterlockedExchange(&g_gonder_hata, 0); gunluk("gonderildi: %ld satir", k);
    } else { InterlockedExchange(&g_gonder_hata, 1); InterlockedExchange(&g_bekleyen, bekleyen + 1); }
}
// OYUNCU NUMARASI: rastgele, bir kez üretilir ("r" + 16 onaltılık hane). Hesap / makine bilgisi OKUNMAZ. Yeri
// %LOCALAPPDATA%\TurkceDublaj\oyuncu.txt: modu silip yeniden kuran aynı numarayla gelir (aynı kişi iki kez sayılmaz). Klasör
// açılamazsa veri klasörü; sınamada hep veri klasörü. Veri klasöründe eski bir oyuncu.txt varsa o taşınır.
static std::wstring oyuncu_yolu() {
    wchar_t y[MAX_PATH]; DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", y, MAX_PATH);
    if (g_sina || !n || n >= MAX_PATH - 40) return g_veri + L"oyuncu.txt";
    std::wstring k = std::wstring(y) + L"\\TurkceDublaj"; CreateDirectoryW(k.c_str(), nullptr);
    if (GetFileAttributesW(k.c_str()) == INVALID_FILE_ATTRIBUTES) return g_veri + L"oyuncu.txt";
    return k + L"\\oyuncu.txt";
}
static void oyuncu_hazirla() {
    std::wstring yol = oyuncu_yolu(); std::string o;
    if (oku(yol, o) && o.size() >= 17 && o[0] == 'r') { g_oyuncu = o.substr(0, 17); return; }
    if (yol != g_veri + L"oyuncu.txt" && oku(g_veri + L"oyuncu.txt", o) && o.size() >= 17 && o[0] == 'r') g_oyuncu = o.substr(0, 17);
    else {
        unsigned char r[8] = {}; BCryptGenRandom(nullptr, r, sizeof r, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
        char h[18] = "r"; for (int i = 0; i < 8; i++) sprintf(h + 1 + i * 2, "%02x", r[i]); g_oyuncu = h;
    }
    HANDLE f = CreateFileW(yol.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(f, g_oyuncu.data(), (DWORD)g_oyuncu.size(), &w, nullptr); CloseHandle(f); }
}
// Dinlenip İŞARETLENMEYEN replik "iyi" sayılır: "Gönder"e basılınca "iyi" yazılır ve sunucuya gider. TEKRAR GÖNDERME YOK: "iyi"
// bir (replik, sürüm) için bir kez yazılır (kararlar.tsv'den geri okunur), gönderim sayacı (gonderildi.txt) aynı satırı ikinci
// kez yollamaz; sunucu da (oyuncu numarası, ses, sürüm) başına SON kaydı sayar. Çağıran g_vk'yı okuyabilir durumda olmalı.
static int iyileri_yaz(const std::vector<std::string>& sesler) {
    int n = 0;
    for (auto& ad : sesler) {
        auto i = g_dizin.find(kucuk(ad)); if (i == g_dizin.end()) continue;
        const Satir& s = g_satir[i->second]; int v = oyundaki(s); if (!v) continue;
        Rapor r = g_rapor[anahtar(s.ses, v)]; if (r.isaret) continue;
        if (!r.iyi && karar_yaz(s.ses, "iyi", v)) n++;
    }
    if (!g_adres.empty()) { InterlockedExchange(&g_simdi, 1); SetEvent(g_cal_olay); }
    return n;
}
static void gonderim_satiri() {                     // pencerenin en altı: "Hepsini gönder" (+ adres varsa gönderim durumu)
    LONG b = g_bekleyen, g = g_gonderilen; char y[200] = "";
    if (!g_adres.empty()) {
        if (g_gonder_hata) sprintf(y, "   |   Gönderilemedi (internet?), %ld satır sırada; sonra yeniden denenir.", b);
        else sprintf(y, "   |   Gönderilmeyi bekleyen: %ld  ·  bu oturumda gönderilen: %ld", b, g);
        ImGui::SameLine(); ImGui::AlignTextToFramePadding(); ImGui::TextColored(g_gonder_hata ? SARI : SOLUK, "%s", y);
    }
    ImGui::SameLine();
    if (dugme("Hepsini gönder", "simdi_gonder")) {   // ciz() g_vk'yı okuma kilidiyle tutuyor
        notlari_yaz(); AcquireSRWLockShared(&g_ck); std::vector<std::string> hepsi; for (auto& c : g_calan) hepsi.push_back(c.ses); ReleaseSRWLockShared(&g_ck);
        int n = iyileri_yaz(hepsi); char d[120]; sprintf(d, g_adres.empty() ? "İşlendi: %d yeni replik \"iyi\" diye kaydedildi" : "%d yeni replik \"iyi\" diye eklendi, gönderiliyor...", n); g_durum = d;
    }
}

// ── 6d) MENÜ KATMANI ──────────────────────────────────────────────────────────────────────────────────────────────
// Oyunun Esc menüsü açıkken sağ üstte, pencere çerçevesi OLMADAN yarı saydam satırlar: SON 10 DİNLENEN replik.
//   [✓|×]  tek düğme, iki yarım: geçerli olan renkli, öteki silik; basınca öbürüne geçer. Dinlenip işaretlenmeyen = ✓ (iyi sayılır).
//   ▶ Türkçesini çal · EN İngilizcesini çal (dosyası varsa).
//   Fare üstündeki satır parlar ve sola doğru uzar, ötekiler soluklaşır. Altta iki küçük düğme: Ayrıntılı panel · Gönder.
//   Gönder: listede GÖRÜNENLER — ✓ olanlar "iyi" diye yazılır (iyileri_yaz), × olanlar zaten kayıtlı; adres varsa hemen gider.
// Fare ancak Tab ile bize geçince tıklanır (g_menu_fare; bkz. dosyanın başı).
static std::string g_menu_calan;                    // "ses|tr" ya da "ses|en": hangi düğme çalıyor (vurgu için)
static std::string g_menu_bilgi; static ULONGLONG g_menu_bilgi_bitis = 0;   // Gönder'den sonraki kısa bilgi
// "Gönder"in SONUCU: basıldığı andaki gönderilen satır sayısı; sunucu kabul edince (g_gonderilen artınca) yazı "Gönderildi"ye
// döner. -1 = bekleyen sonuç yok.
static LONG g_gonder_taban = -1;
static void onay_ciz(ImDrawList* c, ImVec2 m, float u, ImU32 renk, float k) { c->AddLine(ImVec2(m.x - u, m.y), ImVec2(m.x - u * 0.3f, m.y + u * 0.7f), renk, k); c->AddLine(ImVec2(m.x - u * 0.3f, m.y + u * 0.7f), ImVec2(m.x + u, m.y - u * 0.7f), renk, k); }
static void carpi_ciz(ImDrawList* c, ImVec2 m, float u, ImU32 renk, float k) { c->AddLine(ImVec2(m.x - u, m.y - u), ImVec2(m.x + u, m.y + u), renk, k); c->AddLine(ImVec2(m.x - u, m.y + u), ImVec2(m.x + u, m.y - u), renk, k); }
static bool simge(const std::string& kimlik, int tur, bool etkin, bool vurgu, const char* ipucu, const char* yazi = nullptr) {   // tur: 0 çal, 1 yazılı (EN)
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
// [✓|×]: sorunlu=false → ✓ yanar (kayitli: "iyi" diye gönderilmiş = dolu yeşil; değilse yeşil çerçeve), sorunlu=true → × kırmızı yanar
static bool durum_dugmesi(const std::string& kimlik, bool sorunlu, bool kayitli) {
    float b = ImGui::GetFrameHeight(); bool r = ImGui::InvisibleButton(kimlik.c_str(), ImVec2(b * 2.1f, b)); bool ust = ImGui::IsItemHovered(); iz(kimlik);
    ImVec2 a = ImGui::GetItemRectMin(), z = ImGui::GetItemRectMax(); float o = (a.x + z.x) / 2, y = (a.y + z.y) / 2, u = b * 0.19f; auto* c = ImGui::GetWindowDrawList();
    c->AddRectFilled(a, z, IM_COL32(255, 255, 255, ust ? 55 : 26), b * 0.5f);
    ImU32 yesil = IM_COL32(86, 200, 120, 255), kirmizi = IM_COL32(235, 90, 82, 255), silik = IM_COL32(255, 255, 255, 60);
    if (!sorunlu) { if (kayitli) c->AddRectFilled(a, ImVec2(o, z.y), yesil, b * 0.5f, ImDrawFlags_RoundCornersLeft); else c->AddRect(ImVec2(a.x + 1, a.y + 1), ImVec2(o, z.y - 1), yesil, b * 0.5f, ImDrawFlags_RoundCornersLeft, 1.6f); }
    else c->AddRectFilled(ImVec2(o, a.y), z, kirmizi, b * 0.5f, ImDrawFlags_RoundCornersRight);
    onay_ciz(c, ImVec2((a.x + o) / 2, y), u, sorunlu ? silik : kayitli ? IM_COL32(10, 30, 16, 255) : yesil, 2.4f);
    carpi_ciz(c, ImVec2((o + z.x) / 2, y), u * 0.85f, sorunlu ? IM_COL32_WHITE : silik, 2.4f);
    if (ust) ImGui::SetTooltip("%s", sorunlu ? "Sorunlu diye işaretli. Bas: iyi" : "İyi sayılıyor. Bas: sorunlu diye işaretle");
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
static void menu_katmani() {
    ImVec2 e = ImGui::GetIO().DisplaySize; float p = ImGui::GetFontSize(), W = e.x * 0.27f, fh = ImGui::GetFrameHeight(), sh = fh + p * 0.45f, ara = p * 0.28f;
    ImGui::SetNextWindowPos(ImVec2(e.x - p * 1.4f, e.y * 0.07f), ImGuiCond_Always, ImVec2(1, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(p * 0.8f, 0)); ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ara, p * 0.3f));
    std::string ac; bool panel = false; static int ust_satir = -1; int yeni_ust = -1;   // ust_satir: önceki karede farenin üstünde olduğu satır
    if (ImGui::Begin("##menu", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing)) {
        auto* c = ImGui::GetWindowDrawList();
        auto bilgi = [&](const std::string& t, ImU32 renk) {     // zeminsiz, gölgeli yazı
            ImVec2 q = ImGui::GetCursorScreenPos(); c->AddText(ImVec2(q.x + p * 0.6f + 1, q.y + 1), IM_COL32(0, 0, 0, 200), t.c_str());
            c->AddText(ImVec2(q.x + p * 0.6f, q.y), renk, t.c_str()); ImGui::Dummy(ImVec2(W, ImGui::GetTextLineHeight()));
        };
        {   // BAŞLIK. Tuş adları klavye tuşu gibi sarı kutuda (göze çarpsın)
            ImU32 renk = g_menu_fare ? IM_COL32(120, 190, 255, 255) : IM_COL32(235, 235, 235, 230);
            ImVec2 q = ImGui::GetCursorScreenPos(); float x = q.x + p * 0.6f, y = q.y;
            auto yazi = [&](const std::string& t) { c->AddText(ImVec2(x + 1, y + 1), IM_COL32(0, 0, 0, 200), t.c_str()); c->AddText(ImVec2(x, y), renk, t.c_str()); x += ImGui::CalcTextSize(t.c_str()).x; };
            auto tus = [&](const std::string& t) {
                ImVec2 b = ImGui::CalcTextSize(t.c_str()); float px = p * 0.35f, py = p * 0.1f;
                c->AddRectFilled(ImVec2(x, y - py), ImVec2(x + b.x + px * 2, y + b.y + py), IM_COL32(240, 176, 60, 255), p * 0.3f);
                c->AddText(ImVec2(x + px, y), IM_COL32(20, 20, 24, 255), t.c_str()); x += b.x + px * 2;
            };
            yazi("Türkçe dublaj · son dinlenenler"); x += p * 1.6f;
            tus(g_tus_adi);
            if (g_menu_fare) { yazi(" / "); tus("Esc"); yazi(": oyunun menüsüne dön"); } else yazi(": listeyi kullan");
            ImGui::Dummy(ImVec2(W, ImGui::GetTextLineHeight() + p * 0.2f));
        }
        AcquireSRWLockShared(&g_ck); auto son = g_calan; ReleaseSRWLockShared(&g_ck);
        AcquireSRWLockShared(&g_vk); int k = 0; std::vector<std::string> gorunen;
        for (auto& cl : son) {
            auto i = g_dizin.find(kucuk(cl.ses)); if (i == g_dizin.end()) continue;
            const Satir& s = g_satir[i->second]; int v = oyundaki(s); if (!v) continue;           // oyunda Türkçe çalmayan replik listeye girmez
            if (k >= 10) break;
            Rapor rp; { auto q = g_rapor.find(anahtar(s.ses, v)); if (q != g_rapor.end()) rp = q->second; }
            const Surum* x = surum_bul(s, v); std::string tr = x ? x->dosya : ""; gorunen.push_back(s.ses);
            ImGui::PushID(k); ImVec2 a = ImGui::GetCursorScreenPos(); bool bu = ust_satir == k, baska = ust_satir >= 0 && !bu;
            float uz = bu ? p * 0.7f : 0;           // üstündeki satır sola doğru uzar
            if (g_menu_fare && ImGui::IsMouseHoveringRect(a, ImVec2(a.x + W, a.y + sh + p * 0.3f), false)) yeni_ust = k;
            c->AddRectFilled(ImVec2(a.x - uz, a.y), ImVec2(a.x + W, a.y + sh), IM_COL32(8, 10, 14, bu ? 240 : baska ? 120 : g_menu_fare ? 205 : 150), sh * 0.5f);
            if (bu) c->AddRect(ImVec2(a.x - uz, a.y), ImVec2(a.x + W, a.y + sh), IM_COL32(120, 190, 255, 200), sh * 0.5f, 0, 1.5f);
            // sağdaki düğmelerin genişliği: ▶ + (EN) + [✓|×]
            float kf = ImGui::GetFontSize() * 0.72f;
            float sag = fh + ara + fh * 2.1f + sh * 0.3f;
            if (!s.en_wav.empty()) sag += ImGui::GetFont()->CalcTextSizeA(kf, FLT_MAX, 0, "EN").x + fh * 0.7f + ara;
            ImGui::SetCursorScreenPos(ImVec2(a.x + sh * 0.4f - uz, a.y + (sh - fh) / 2));
            if (ImGui::InvisibleButton("satir", ImVec2(W - sh * 0.4f - sag + uz, fh))) ac = s.ses;          // metne basınca ayrıntılı panel o replikte
            iz("menu_satir:" + s.ses);
            {   ImVec2 t0 = ImGui::GetItemRectMin(); float y = t0.y + (fh - ImGui::GetTextLineHeight()) / 2; int al = baska ? 120 : 255;
                std::string ad = s.konusan.empty() ? "?" : s.konusan, mt = s.tr.empty() ? s.en : s.tr; float aw = ImGui::CalcTextSize(ad.c_str()).x;
                c->AddText(ImVec2(t0.x, y), IM_COL32(255, 255, 255, al), ad.c_str());
                c->AddText(ImVec2(t0.x + aw + p * 0.5f, y), IM_COL32(205, 208, 214, baska ? 100 : bu ? 255 : 210), sigdir(mt, W - sh * 0.4f - sag + uz - aw - p * 0.6f).c_str());
            }
            ULONGLONG su_c = GetTickCount64();
            bool caliyor = g_caliyor && (g_cal_banka ? (g_fsb_caliyor != 0 || su_c - g_cal_an < 800) : su_c < g_caliyor_bitis);
            bool c_tr = caliyor && g_menu_calan == s.ses + "|tr", c_en = caliyor && g_menu_calan == s.ses + "|en";
            ImGui::SameLine(0, ara);
            if (simge("menu_cal:" + s.ses, 0, !tr.empty(), c_tr, c_tr ? "Durdur" : "Türkçesini çal")) { if (c_tr) cal("", 0); else { cal(tr, x->sure, s.ses + "|tr"); g_menu_calan = s.ses + "|tr"; } }
            if (!s.en_wav.empty()) { ImGui::SameLine(0, ara); if (simge("menu_en:" + s.ses, 1, true, c_en, c_en ? "Durdur" : "İngilizcesini çal", "EN")) { if (c_en) cal("", 0); else { cal(s.en_wav, 60, s.ses + "|en"); g_menu_calan = s.ses + "|en"; } } }
            ImGui::SameLine(0, ara);
            if (durum_dugmesi("menu_durum:" + s.ses, rp.isaret, rp.iyi)) {
                karar_yaz(s.ses, rp.isaret ? "isaret_geri" : "isaret", v);
                gunluk("menu: %s -> %s", s.ses.c_str(), rp.isaret ? "iyi" : "sorunlu");
            }
            ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + sh)); ImGui::Dummy(ImVec2(W, 0));
            ImGui::PopID(); k++;
        }
        if (!k) bilgi("Henüz Türkçe replik dinlenmedi. Bozuk ses duyunca oyunda " + g_tus_adi + ".", IM_COL32(220, 220, 225, 200));
        if (g_gonder_taban >= 0) {                  // Gönder'in sonucu geldi mi
            LONG g = g_gonderilen;
            if (g > g_gonder_taban) { char d[160];
                if (g_son_alinan == 0 && g_son_red > 0) sprintf(d, "Sunucu kabul etmedi (%ld satır). Günlüğe yazıldı.", (long)g_son_red);
                else if (g_son_red > 0) sprintf(d, "Gönderildi: %ld satır alındı, %ld satır reddedildi.", (long)g_son_alinan, (long)g_son_red);
                else sprintf(d, "Gönderildi ✓ (%ld satır). Teşekkürler!", g - g_gonder_taban);
                g_menu_bilgi = d; g_menu_bilgi_bitis = GetTickCount64() + 6000; g_gonder_taban = -1; }
            else if (g_gonder_hata) { g_menu_bilgi_bitis = 0; g_gonder_taban = -1; }   // hata satırı aşağıda kalıcı görünür
            else if (GetTickCount64() >= g_menu_bilgi_bitis) g_gonder_taban = -1;
        }
        if (GetTickCount64() < g_menu_bilgi_bitis) bilgi(g_menu_bilgi, IM_COL32(140, 220, 160, 255));
        else if (!g_adres.empty() && g_gonder_hata) bilgi("Gönderilemedi (internet?). Sonra yeniden denenir.", IM_COL32(240, 205, 90, 255));
        {   // ALT: iki küçük düğme, sağa yaslı
            float w1 = ImGui::CalcTextSize("Ayrıntılı panel").x + p * 1.6f, w2 = ImGui::CalcTextSize("Gönder").x + p * 1.8f, h = fh + p * 0.15f;
            ImVec2 q = ImGui::GetCursorScreenPos(); ImGui::SetCursorScreenPos(ImVec2(q.x + W - w1 - w2 - ara * 2, q.y + p * 0.15f));
            if (hap_dugme("menu_panel", "Ayrıntılı panel", w1, h, IM_COL32(30, 34, 42, g_menu_fare ? 225 : 140), IM_COL32(60, 68, 84, 240))) panel = true;
            ImGui::SameLine(0, ara * 2);
            if (hap_dugme("menu_gonder", "Gönder", w2, h, IM_COL32(40, 96, 160, g_menu_fare ? 230 : 140), IM_COL32(52, 128, 210, 245)) && k) {
                int n = iyileri_yaz(gorunen); char d[140];
                if (g_adres.empty()) sprintf(d, "İşlendi: listedeki %d replik (%d yeni \"iyi\").", k, n);
                else if (n == 0 && g_bekleyen == 0) sprintf(d, "Bunlar daha önce gönderilmiş; gönderilecek yeni bir şey yok.");
                else { sprintf(d, "Gönderiliyor: listedeki %d replik...", k); g_gonder_taban = g_gonderilen; }
                g_menu_bilgi = d; g_menu_bilgi_bitis = GetTickCount64() + (g_gonder_taban >= 0 ? 20000 : 5000); gunluk("menu gonder: %d gorunen, %d yeni iyi/onay", k, n);
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Listede görünenleri gönder: ✓ iyi, × sorunlu. Aynı replik ikinci kez gönderilmez.");
        }
        ReleaseSRWLockShared(&g_vk);
    }
    ImGui::End(); ImGui::PopStyleVar(2); ust_satir = yeni_ust;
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
static volatile LONG g_kapat_iste;
static void kare(IDXGISwapChain* s) {
    if (!hazirla(s)) return;
    if (InterlockedExchange(&g_kapat_iste, 0) && g_acik) ac_kapat();   // sınama kapısı
    if (!g_ilk_kare) g_ilk_kare = GetTickCount64();
    {   // MENÜ: işaretler 200 ms aynı kalınca kabul (geçişte titreme olmasın)
        static bool ham_son = false; static ULONGLONG degisim = 0; ULONGLONG su = GetTickCount64();
        HWND fg = GetForegroundWindow(); bool on2 = GetAncestor(fg, GA_ROOT) == GetAncestor(g_pencere, GA_ROOT);
        // menü: oyunun duraklattığı en az 2 ses kanalı. "Oyun önde" ŞART DEĞİL: odak kaybında da oyun sesleri duraklatır → liste
        // görünür kalır, oyuna dönünce kalkar.
        // TUŞ KOŞULU: ara sahne başlarken de oyun ses kanallarını duraklatıyor. Duraklama ancak Esc (ya da gamepad Start)
        // basıldıktan en çok 1,5 sn sonra başladıysa menü sayılır; tuşsuz duraklama günlüğe yazılır, liste çıkmaz.
        static bool esc_onceki = false; static ULONGLONG tus_an = 0;
        bool esc = a_gaks && (a_gaks(VK_ESCAPE) & 0x8000) != 0; if (esc && !esc_onceki) tus_an = su; esc_onceki = esc;
        if (start_basildi()) tus_an = su;
        static bool tuslu = false; static bool dur_onceki = false; bool dur = g_dur_adet >= 2;
        if (dur && !dur_onceki) { tuslu = g_sina || (tus_an && su - tus_an < 1500); if (!tuslu) gunluk("tussuz duraklatma (ara sahne?): menu sayilmadi"); }
        dur_onceki = dur;
        bool ham = g_menu_sina || (dur && tuslu);
        static int bil_son = -1; int bil = on2 * 10 + (g_dur_adet >= 2);
        // GİZLİLİK: öndeki pencerenin sınıfı / başlığı günlüğe YAZILMAZ (oyuncu Alt+Tab ile tarayıcıya, sohbete geçebilir; günlük
        // sorun bildirirken paylaşılır). Yalnız "oyun önde mi" yazılır.
        if (bil != bil_son) { bil_son = bil; gunluk("menu sinyali: onde %d, duraklatilan kanal %ld", on2, (long)g_dur_adet); }
        if (ham != ham_son) { ham_son = ham; degisim = su; }
        bool m = ham && su - degisim > 200 && !g_acik && g_liste_hazir;
        if (m != g_menu) {
            g_menu = m; gunluk("oyun menusu %s", m ? "acildi" : "kapandi");
            if (!m && !g_acik) { menu_fare(false); if (!g_menu_calan.empty()) { cal("", 0); g_menu_calan.clear(); } }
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
    else io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);   // menü yokken fare bizde değil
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
    __except (EXCEPTION_EXECUTE_HANDLER) { g_bozuk = true; InterlockedExchange(&g_acik, 0); InterlockedExchange(&g_menu_fare, 0);   // giriş oyuna döner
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

// Sınama kapısı (yalnız YONETICI_SINA ortam değişkeni varken; oyunsuz otomatik sınama programı için): pencereyi aç/kapat,
// sahte fare, öğe yeri sor. Oyunda etkisiz (değişken yoksa hep 0 döner).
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
    if (is == 10) { InterlockedExchange(&g_simdi, 1); SetEvent(g_cal_olay); return 1; }       // "Hepsini gönder"
    if (is == 11) return g_gonderilen;
    if (is == 13) { g_menu_sina = bas != 0; return 1; }   // oyunun menüsü açıkmış gibi yap
    if (is == 14) return g_acik;
    if (is == 15) return g_dur_adet;
    if (is == 16) { InterlockedExchange(&g_isaret_iste, 0); menu_fare(bas != 0); return g_menu_fare; }   // menüde fareyi al / ver (çizim iş parçacığı dışında: yalnız sınama)
    if (is == 17) return g_menu_fare;
    if (is == 18) { int n = 0; for (auto& q : g_rapor) n += q.second.isaret; return n; }             // işaretli (×) kayıt sayısı
    if (is == 20) { int n = 0; for (auto& q : g_rapor) n += q.second.iyi; return n; }                // "iyi" kayıt sayısı
    return 0;
}
extern "C" int WINAPI YoneticiDugme_v(const char* ad, float* xy) {
    if (!g_sina) return 0;
    auto i = g_yer.find(ad); if (i == g_yer.end()) return 0;
    xy[0] = i->second.x; xy[1] = i->second.y; return 1;
}

static LPSTR (WINAPI *a_gcla)() = nullptr;
static std::string g_epic_dil, g_komut_satiri;
static LPSTR WINAPI k_gcla() {
    if (!g_komut_satiri.empty()) return &g_komut_satiri[0];
    const char* asil = a_gcla ? a_gcla() : "";
    std::string s = asil ? asil : "";
    if (!g_epic_dil.empty()) {
        std::string k = kucuk(s);
        size_t p = k.find("-epiclocale=");
        if (p != std::string::npos) {
            size_t v = p + 12, e = v;
            while (e < s.size() && (uint8_t)s[e] > ' ' && s[e] != '"') e++;
            s.replace(v, e - v, g_epic_dil);
        } else {
            s += " -epiclocale=" + g_epic_dil;
        }
    }
    g_komut_satiri = s;
    return &g_komut_satiri[0];
}
static std::string epic_dil_sec(const std::string& ayar) {
    std::string d = kucuk(ayar);
    if (d == "kapali" || d == "yok" || d == "0") return "";
    if (d == "ita" || d == "it") return "it";
    if (d == "kor" || d == "ko") return "ko";
    bool epic = GetModuleHandleW(L"EOSSDK-Win32-Shipping.dll") != nullptr ||
                GetFileAttributesW((g_oyun_kok + L".egstore").c_str()) != INVALID_FILE_ATTRIBUTES;
    if (!epic) return "";
    if (GetFileAttributesW((g_oyun_kok + L"TR_Dublaj\\liste.txt").c_str()) != INVALID_FILE_ATTRIBUTES ||
        GetFileAttributesW((g_oyun_kok + L"TR_yedek\\_kurulu\\TR_Dublaj.txt").c_str()) != INVALID_FILE_ATTRIBUTES) return "it";
    if (GetFileAttributesW((g_oyun_kok + L"TR_Altyazi\\liste.txt").c_str()) != INVALID_FILE_ATTRIBUTES ||
        GetFileAttributesW((g_oyun_kok + L"TR_yedek\\_kurulu\\TR_Altyazi.txt").c_str()) != INVALID_FILE_ATTRIBUTES) return "ko";
    return "it";
}

static void kur() {
    wchar_t y[MAX_PATH]; DWORD yn = GetModuleFileNameW(g_ben, y, MAX_PATH); if (!yn || yn >= MAX_PATH) return;
    wchar_t* k = wcsrchr(y, L'\\'); if (!k) return;
    std::wstring klasor(y, k + 1), ini_yol = klasor + INI_ADI;     // yol sabit tamponda birleştirilmez: uzun oyun yolunda taşma olmasın
    std::string ic; if (!oku(ini_yol, ic)) return;        // ini yok → mod kapalı, yalnız vekil
    // ini satırları: anahtar=değer (veri, isaret_tusu, gonder, paket). Eşittirsiz tek satır = veri klasörü (eski biçim).
    std::string veri, tus, adres, epic_ayar;
    for (std::string& l : bol(ic, '\n')) {
        while (!l.empty() && (uint8_t)l.back() <= ' ') l.pop_back(); size_t b = 0; while (b < l.size() && (uint8_t)l[b] <= ' ') b++; l.erase(0, b);
        if (l.empty() || l[0] == ';' || l[0] == '#' || l[0] == '[') continue;
        size_t e = l.find('='); if (e == std::string::npos) { veri = l; continue; }
        std::string a = kucuk(l.substr(0, e)), d = l.substr(e + 1); while (!a.empty() && a.back() == ' ') a.pop_back(); while (!d.empty() && d[0] == ' ') d.erase(0, 1);
        if (a == "veri") veri = d; else if (a == "isaret_tusu") tus = d; else if (a == "gonder") adres = d; else if (a == "paket") g_paket = d; else if (a == "epic_dil") epic_ayar = d;
    }
    g_oyun_kok = klasor + L"..\\..\\";                // DLL Build\Final (veya Build\FinalEpic) içinde → oyunun klasörü iki üstte
    if (veri.empty()) veri = "TurkceDublaj_GeriBildirim";      // varsayılan: DLL'in yanındaki klasör
    if (veri.back() != '\\') veri += '\\';
    g_veri = genis(veri); if (g_veri.size() < 2 || (g_veri[1] != L':' && g_veri[0] != L'\\')) g_veri = klasor + g_veri;   // göreli yol: DLL'in yanı
    CreateDirectoryW(g_veri.c_str(), nullptr);
    if (GetFileAttributesW(g_veri.c_str()) == INVALID_FILE_ATTRIBUTES) { g_veri.clear(); return; }
    if (!tus.empty()) { int v = tus_coz(tus); if (v) { g_isaret_tusu = v; g_tus_adi = tus; } }
    wchar_t s[8]; g_sina = GetEnvironmentVariableW(L"YONETICI_SINA", s, 8) > 0;      // oyuncu_hazirla'dan ÖNCE (sınamada gerçek numaraya dokunulmaz)
    if (!adres.empty()) { g_adres = genis(adres); oyuncu_hazirla(); }
    gunluk("=== oyun acildi (surec %lu)%s, topluluk %s, isaret tusu %s, gonderim %s ===", GetCurrentProcessId(), g_sina ? " SINAMA" : "",
           MOD_SURUM, g_tus_adi.c_str(), g_adres.empty() ? "kapali" : "acik");
    if (HMODULE f = GetModuleHandleW(L"fmodex.dll")) {
        f_ad  = (FnAd) GetProcAddress(f, "?getName@Sound@FMOD@@QAG?AW4FMOD_RESULT@@PADH@Z");
        f_boy = (FnBoy)GetProcAddress(f, "?getLength@Sound@FMOD@@QAG?AW4FMOD_RESULT@@PAII@Z");
        f_birak = (FnBirak)GetProcAddress(f, "?release@Sound@FMOD@@QAG?AW4FMOD_RESULT@@XZ");
        f_caliyor = (FnCaliyor)GetProcAddress(f, "?isPlaying@Channel@FMOD@@QAG?AW4FMOD_RESULT@@PA_N@Z");
        f_alt = (FnAlt)GetProcAddress(f, "?getSubSound@Sound@FMOD@@QAG?AW4FMOD_RESULT@@HPAPAV12@@Z");
        f_kanal_stop = (FnKanalStop)GetProcAddress(f, "?stop@Channel@FMOD@@QAG?AW4FMOD_RESULT@@XZ");
        gunluk("banka calma: getSubSound=%d Channel::stop=%d", f_alt != nullptr, f_kanal_stop != nullptr);
        gunluk("kancalar 4: getLength=%d release=%d isPlaying=%d", f_boy != nullptr, f_birak != nullptr, f_caliyor != nullptr);
    }
    bool p = iat("fmodex.dll", "?playSound@System@FMOD@@QAG?AW4FMOD_RESULT@@W4FMOD_CHANNELINDEX@@PAVSound@2@_NPAPAVChannel@2@@Z", (void*)k_play, (void**)&a_play);
    bool d1 = iat("dxgi.dll", "CreateDXGIFactory1", (void*)k_fab, (void**)&a_fab), d0 = iat("dxgi.dll", "CreateDXGIFactory", (void*)k_fab0, (void**)&a_fab0);
    d1 = d1 || iat_gecikmeli("dxgi.dll", "CreateDXGIFactory1", (void*)k_fab); d0 = d0 || iat_gecikmeli("dxgi.dll", "CreateDXGIFactory", (void*)k_fab0);
    bool d11 = iat("d3d11.dll", "D3D11CreateDevice", (void*)k_aygit11, (void**)&a_aygit11);
    bool ak = iat("fmodex.dll", "?createStream@System@FMOD@@QAG?AW4FMOD_RESULT@@PBDIPAUFMOD_CREATESOUNDEXINFO@@PAPAVSound@2@@Z", (void*)k_akis, (void**)&a_akis);
    bool se = iat("fmodex.dll", "?createSound@System@FMOD@@QAG?AW4FMOD_RESULT@@PBDIPAUFMOD_CREATESOUNDEXINFO@@PAPAVSound@2@@Z", (void*)k_ses, (void**)&a_ses);
    gunluk("kancalar 2: D3D11CreateDevice=%d createStream=%d createSound=%d", d11, ak, se);
    iat("user32.dll", "GetAsyncKeyState", (void*)k_gaks, (void**)&a_gaks); iat("user32.dll", "GetKeyState", (void*)k_gks, (void**)&a_gks);
    iat("user32.dll", "SetCursorPos", (void*)k_scp, (void**)&a_scp); iat("user32.dll", "GetCursorPos", (void*)k_gcp, (void**)&a_gcp);
    iat("user32.dll", "ClipCursor", (void*)k_clip, (void**)&a_clip);
    bool pw = iat("user32.dll", "PeekMessageW", (void*)k_pmw, (void**)&a_pmw), pa = iat("user32.dll", "PeekMessageA", (void*)k_pma, (void**)&a_pma);
    gunluk("kancalar 6: PeekMessageW=%d PeekMessageA=%d", pw, pa);
    bool kd = iat("fmodex.dll", "?setPaused@Channel@FMOD@@QAG?AW4FMOD_RESULT@@_N@Z", (void*)k_kanal_dur, (void**)&a_kanal_dur);
    gunluk("kancalar 7: Channel::setPaused=%d (menu isareti)", kd);
    iat("user32.dll", "RegisterRawInputDevices", (void*)k_rrid, (void**)&a_rrid);
    g_epic_dil = epic_dil_sec(epic_ayar);
    if (!g_epic_dil.empty()) {
        bool gca = iat("kernel32.dll", "GetCommandLineA", (void*)k_gcla, (void**)&a_gcla);
        gunluk("epic dil yonlendirmesi: %s (GetCommandLineA=%d)", g_epic_dil.c_str(), gca);
    }
    gunluk("kancalar: playSound=%d getName=%d fabrika1=%d fabrika=%d", p, f_ad != nullptr, d1, d0);
    g_cal_olay = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HANDLE h = CreateThread(nullptr, 0, yardimci, nullptr, 0, nullptr); if (h) CloseHandle(h);
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD n, void*) {
    if (n == DLL_PROCESS_ATTACH) { g_ben = h; DisableThreadLibraryCalls(h); kur(); }
    else if (n == DLL_PROCESS_DETACH && !g_veri.empty()) kuyrugu_yaz(false);
    return TRUE;
}
