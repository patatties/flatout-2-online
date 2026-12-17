// Bijwerken bij het starten. GitHub-release (laatste, geen prerelease) bevat:
//   checksums.txt              SHA-256 van alle assets
//   FlatOut2Online-update.txt  "x.y.z <sha256 van de .bin>"
//   FlatOut2Online-update.bin  [Upd][start.exe zonder icoon][hook.dll]  (alleen eigen code, geen spelbestanden)
// Een draaiende .exe kan zichzelf niet overschrijven. Daarom start de nieuwe starter uit My Games als hulpje (FO2_APPLY), wacht tot de oude weg is,
// zet hook.dll in de vrije reserveplek van de ene .exe en zet als laatste de starter om. Een starter gebruikt alleen een plek met zijn eigen versie:
// wordt het eerder afgebroken, dan blijft de oude versie gewoon werken.
// Kan de .exe niet geschreven worden (alleen-lezen of in gebruik), dan zet het hulpje de nieuwe starter en hook.dll in My Games\FlatOut 2\cache;
// de volgende start laadt ze van daar (StartCache in start.cpp). --update-only wacht op het hulpje en geeft diens echte uitslag terug.
#pragma once
#include <winhttp.h>
#include <bcrypt.h>
#include "version.h"
namespace up {
struct Upd { char magic[8]; DWORD start, hook; };
static const wchar_t* BASE = L"https://github.com/patatties/flatout-2-online/releases/latest/download/";
static void Log(const wchar_t* f, ...) {
    wchar_t b[600], l[700]; va_list v; va_start(v, f); _vsnwprintf_s(b, _TRUNCATE, f, v); va_end(v); SYSTEMTIME t; GetLocalTime(&t);
    int n = swprintf_s(l, L"%04d-%02d-%02d %02d:%02d:%02d %s\r\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, b); char u[2000]; n = WideCharToMultiByte(CP_UTF8, 0, l, n, u, sizeof u, 0, 0);
    HANDLE h = CreateFileW((g_home + L"\\update.log").c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, 0, OPEN_ALWAYS, 0, 0); DWORD r; if (h != INVALID_HANDLE_VALUE) { WriteFile(h, u, n, &r, 0); CloseHandle(h); }
}
static bool Save(const W& p, const BYTE* b, DWORD n) { HANDLE f = CreateFileW(p.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); DWORD r; if (f == INVALID_HANDLE_VALUE) return false; bool ok = WriteFile(f, b, n, &r, 0) && r == n; CloseHandle(f); return ok; }
static bool PutFile(const W& p, const BYTE* b, DWORD n) { W t = p + L".new"; HANDLE f = CreateFileW(t.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); DWORD r; if (f == INVALID_HANDLE_VALUE) return false; bool ok = WriteFile(f, b, n, &r, 0) && r == n; CloseHandle(f); return ok && MoveFileExW(t.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING); }
static int Ver(const char* s) { int a = 0, b = 0, c = 0; return sscanf_s(s, "%d.%d.%d", &a, &b, &c) == 3 && a >= 0 && b >= 0 && c >= 0 && b < 1000 && c < 1000 && a < 1000 ? a * 1000000 + b * 1000 + c : -1; }
static bool Get(const W& url, std::vector<BYTE>& o, DWORD max, DWORD* code) { // hooguit een paar seconden wachten: zonder internet moet het spel gewoon starten
    o.clear(); *code = 0; URL_COMPONENTS c = {sizeof c}; wchar_t host[256], path[1024]; c.lpszHostName = host; c.dwHostNameLength = 256; c.lpszUrlPath = path; c.dwUrlPathLength = 1024; if (!WinHttpCrackUrl(url.c_str(), 0, 0, &c)) return false;
    HINTERNET s = WinHttpOpen(L"FlatOut2Online", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, 0, 0, 0), k = 0, q = 0; bool ok = false; if (!s) return false; WinHttpSetTimeouts(s, 3000, 3000, 3000, 5000);
    if ((k = WinHttpConnect(s, host, c.nPort, 0)) && (q = WinHttpOpenRequest(k, L"GET", path, 0, 0, 0, WINHTTP_FLAG_REFRESH | (c.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0))) && WinHttpSendRequest(q, 0, 0, 0, 0, 0, 0) && WinHttpReceiveResponse(q, 0)) {
        DWORD n = sizeof *code; WinHttpQueryHeaders(q, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, 0, code, &n, 0); ULONGLONG end = GetTickCount64() + 60000; ok = *code == 200;
        while (ok) { DWORD a = 0, r = 0; if (!WinHttpQueryDataAvailable(q, &a) || GetTickCount64() > end || o.size() + a > max) { ok = false; break; } if (!a) break; size_t z = o.size(); o.resize(z + a); if (!WinHttpReadData(q, &o[z], a, &r)) ok = false; o.resize(z + r); }
    }
    if (q) WinHttpCloseHandle(q); if (k) WinHttpCloseHandle(k); WinHttpCloseHandle(s); return ok;
}
static std::string Sha(const std::vector<BYTE>& b) {
    BCRYPT_ALG_HANDLE a; BYTE h[32]; std::string s; if (BCryptOpenAlgorithmProvider(&a, BCRYPT_SHA256_ALGORITHM, 0, 0)) return s; BCRYPT_HASH_HANDLE x;
    if (!BCryptCreateHash(a, &x, 0, 0, 0, 0, 0)) { if (!BCryptHashData(x, (PUCHAR)b.data(), (ULONG)b.size(), 0) && !BCryptFinishHash(x, h, 32, 0)) for (BYTE c : h) { char t[3]; sprintf_s(t, "%02x", c); s += t; } BCryptDestroyHash(x); }
    BCryptCloseAlgorithmProvider(a, 0); return s;
}
// Zoekt de SHA-256 van een bestand in checksums.txt (regels "<hex> *<naam>" of "<hex>  <naam>").
static bool SumFor(const std::vector<BYTE>& raw, const char* name, std::string& out) {
    size_t i = 0; while (i < raw.size()) {
        size_t e = i; while (e < raw.size() && raw[e] != '\n') e++; std::string line((const char*)raw.data() + i, e - i); i = e + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t p = 0; while (p < line.size() && (line[p] == ' ' || line[p] == '\t')) p++;
        if (p + 64 > line.size()) continue; bool hex = true;
        for (size_t k = 0; k < 64; k++) { char c = line[p + k]; if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))) { hex = false; break; } }
        if (!hex) continue; std::string h = line.substr(p, 64); p += 64;
        for (auto& c : h) if (c >= 'A' && c <= 'F') c = (char)(c - 'A' + 'a');
        while (p < line.size() && (line[p] == ' ' || line[p] == '\t')) p++; if (p < line.size() && line[p] == '*') p++;
        while (p < line.size() && (line[p] == ' ' || line[p] == '\t')) p++;
        const char* f = line.c_str() + p; const char* s = strrchr(f, '/'); if (s) f = s + 1; s = strrchr(f, '\\'); if (s) f = s + 1;
        if (_stricmp(f, name) == 0) { out = h; return true; }
    }
    return false;
}
static bool Run(const W& exe, const wchar_t* args, HANDLE* hp = 0) { W c = L"\"" + exe + L"\" " + args; std::vector<wchar_t> b(c.begin(), c.end()); b.push_back(0); STARTUPINFOW s = {sizeof s}; PROCESS_INFORMATION p; if (!CreateProcessW(exe.c_str(), b.data(), 0, 0, FALSE, 0, 0, 0, &s, &p)) return false; AllowSetForegroundWindow(p.dwProcessId); CloseHandle(p.hThread); if (hp) *hp = p.hProcess; else CloseHandle(p.hProcess); return true; }
// Cache voor als de .exe niet schrijfbaar is: My Games\FlatOut 2\cache\{starter.exe,hook.dll,manifest.txt}
static W CacheFile(const wchar_t* n) { return g_home + L"\\cache\\" + n; }
struct Meta { char ver[16]; unsigned long long hookHash; DWORD hookSize; unsigned long long startHash; DWORD startSize; };
static bool ReadMeta(Meta& m) {
    std::vector<BYTE> b; if (!Slurp(CacheFile(L"manifest.txt"), b) || b.empty() || b.size() >= 256) return false; b.push_back(0);
    char v[16] = ""; unsigned long long hh = 0, sh = 0; unsigned long hs = 0, ss = 0;
    if (sscanf_s((char*)b.data(), "%15s %16llx %lu %16llx %lu", v, 16u, &hh, &hs, &sh, &ss) != 5) return false;
    if (Ver(v) < 0 || hs == 0 || hs > pk::SLOT_MAX || ss < 1024 || ss > pk::SLOT_AT) return false;
    memset(&m, 0, sizeof m); strcpy_s(m.ver, v); m.hookHash = hh; m.hookSize = (DWORD)hs; m.startHash = sh; m.startSize = (DWORD)ss; return true;
}
static bool Cache() {
    std::vector<BYTE> st, hk;
    if (!Slurp(g_home + L"\\bin\\starter.exe", st) || st.size() < 1024 || st.size() > pk::SLOT_AT) { Log(L"hulpje voor cache niet gevonden"); return false; }
    if (!Slurp(g_home + L"\\bin\\starter.dll", hk) || hk.empty() || hk.size() > pk::SLOT_MAX) { Log(L"online deel voor cache niet gevonden"); return false; }
    SHCreateDirectoryExW(0, (g_home + L"\\cache").c_str(), 0);
    if (!PutFile(CacheFile(L"hook.dll"), hk.data(), (DWORD)hk.size()) || !PutFile(CacheFile(L"starter.exe"), st.data(), (DWORD)st.size())) { Log(L"cache schrijven mislukt (%lu)", GetLastError()); return false; }
    char line[200]; sprintf_s(line, "%s %016llx %lu %016llx %lu\r\n", FO2_VERSION, Hash(hk.data(), hk.size()), (unsigned long)hk.size(), Hash(st.data(), st.size()), (unsigned long)st.size());
    if (!PutFile(CacheFile(L"manifest.txt"), (const BYTE*)line, (DWORD)strlen(line))) { Log(L"cache manifest schrijven mislukt (%lu)", GetLastError()); return false; }
    Log(L"alleen-lezen: %hs in de cache gezet", FO2_VERSION); return true;
}
static void DropCache() { for (const wchar_t* n : {L"starter.exe", L"hook.dll", L"manifest.txt"}) DeleteFileW(CacheFile(n).c_str()); }
// 0 = actueel, 1 = mislukt, 2 = uitgezet, 3 = het hulpje loopt: meteen stoppen (of bij --update-only: wachten op *helper)
static int Check(const W& exe, const wchar_t* args, bool test, HANDLE* helper = 0) {
    if (!GetPrivateProfileIntW(L"Update", L"Auto", 1, (g_home + L"\\FlatOut2Online.ini").c_str())) { Log(L"updates staan uit"); return 2; }
    W base = BASE; wchar_t u[500]; if (test && GetEnvironmentVariableW(L"FO2_UPDATE_URL", u, 500)) base = u;
    std::vector<BYTE> sums, t, b; DWORD code;
    if (!Get(base + L"checksums.txt", sums, 65536, &code)) { if (code == 404) { Log(L"nog geen release met checksums.txt; %hs blijft", FO2_VERSION); return 0; } Log(L"checksums.txt ophalen mislukt (http %lu)", code); return 1; }
    std::string wantTxt, wantBin;
    if (!SumFor(sums, "FlatOut2Online-update.txt", wantTxt) || !SumFor(sums, "FlatOut2Online-update.bin", wantBin)) { Log(L"checksums.txt onvolledig; %hs blijft", FO2_VERSION); return 1; }
    if (!Get(base + L"FlatOut2Online-update.txt", t, 200, &code)) { if (code == 404) { Log(L"nog geen release met een update; %hs blijft", FO2_VERSION); return 0; } Log(L"controleren mislukt (http %lu)", code); return 1; }
    if (_stricmp(Sha(t).c_str(), wantTxt.c_str())) { Log(L"checksum van update.txt klopt niet; %hs blijft", FO2_VERSION); return 1; }
    t.push_back(0); char v[16] = "", h[65] = ""; if (sscanf_s((char*)t.data(), "%15s %64s", v, 16u, h, 65u) != 2 || Ver(v) < 0 || strlen(h) != 64) { Log(L"updatebericht niet herkend"); return 1; }
    if (Ver(v) <= Ver(FO2_VERSION)) { Log(L"actueel: %hs", FO2_VERSION); return 0; }
    if (!Get(base + L"FlatOut2Online-update.bin", b, 4 << 20, &code)) { Log(L"downloaden van %hs mislukt (http %lu)", v, code); return 1; }
    std::string got = Sha(b);
    if (_stricmp(got.c_str(), wantBin.c_str()) || _stricmp(got.c_str(), h)) { Log(L"checksum van update.bin klopt niet; %hs blijft", FO2_VERSION); return 1; }
    Upd* d = (Upd*)b.data(); if (b.size() < sizeof *d || memcmp(d->magic, "FO2UPD01", 8) || d->start > pk::SLOT_AT || d->hook > pk::SLOT_MAX || sizeof *d + (size_t)d->start + d->hook != b.size()) { Log(L"download van %hs is beschadigd; %hs blijft", v, FO2_VERSION); return 1; }
    W e = g_home + L"\\bin\\starter.exe"; BYTE* p = b.data() + sizeof *d; if (!Save(e, p, d->start) || !Save(g_home + L"\\bin\\starter.dll", p + d->start, d->hook)) { Log(L"opslaan mislukt (%lu)", GetLastError()); return 1; }
    wchar_t pid[16]; swprintf_s(pid, L"%lu", GetCurrentProcessId()); SetEnvironmentVariableW(L"FO2_APPLY", exe.c_str()); SetEnvironmentVariableW(L"FO2_APPLY_PID", pid); SetEnvironmentVariableW(L"FO2_APPLY_OLD", W(FO2_VERSION, FO2_VERSION + strlen(FO2_VERSION)).c_str());
    if (helper) SetEnvironmentVariableW(L"FO2_APPLY_SYNC", L"1"); else SetEnvironmentVariableW(L"FO2_APPLY_SYNC", 0);
    HANDLE hp = 0; bool ok = Run(e, args, helper ? &hp : 0); SetEnvironmentVariableW(L"FO2_APPLY", 0); SetEnvironmentVariableW(L"FO2_APPLY_SYNC", 0); if (!ok) { Log(L"hulpje start niet (%lu)", GetLastError()); return 1; }
    if (helper) *helper = hp; Log(L"%hs -> %hs: gedownload en gecontroleerd", FO2_VERSION, v); return 3;
}
// Het icoon is van het spel en zit dus niet in de release: neem het over uit de bestaande .exe.
struct Cp { HMODULE m; HANDLE u; bool ok; };
static BOOL CALLBACK Lang(HMODULE m, LPCWSTR t, LPCWSTR n, WORD l, LONG_PTR q) { Cp* c = (Cp*)q; HRSRC r = FindResourceExW(m, t, n, l); HGLOBAL g = r ? LoadResource(m, r) : 0; if (!g || !UpdateResourceW(c->u, t, n, l, LockResource(g), SizeofResource(m, r))) c->ok = false; return TRUE; }
static BOOL CALLBACK Name(HMODULE m, LPCWSTR t, LPWSTR n, LONG_PTR q) { EnumResourceLanguagesW(m, t, n, Lang, q); return TRUE; }
static bool Icon(const W& from, const W& to) {
    Cp c = {LoadLibraryExW(from.c_str(), 0, LOAD_LIBRARY_AS_DATAFILE), BeginUpdateResourceW(to.c_str(), FALSE), true}; if (c.m && c.u) { EnumResourceNamesW(c.m, (LPCWSTR)RT_ICON, Name, (LONG_PTR)&c); EnumResourceNamesW(c.m, (LPCWSTR)RT_GROUP_ICON, Name, (LONG_PTR)&c); } else c.ok = false;
    if (c.m) FreeLibrary(c.m); if (c.u && !EndUpdateResourceW(c.u, !c.ok)) c.ok = false; return c.ok;
}
static bool Put(HANDLE f, DWORD o, const void* b, DWORD n) { LARGE_INTEGER l; l.QuadPart = o; DWORD r; std::vector<BYTE> k(n); return SetFilePointerEx(f, l, 0, FILE_BEGIN) && WriteFile(f, b, n, &r, 0) && r == n && FlushFileBuffers(f) && pk::ReadAt(f, o, k.data(), n) && !memcmp(k.data(), b, n); }
// resultaat: 0 = klaar, 1 = de .exe is niet te schrijven (alleen-lezen of in gebruik; cache), 2 = andere fout
static int Write(const W& exe, const char* old) {
    W bin = g_home + L"\\bin\\", me = bin + L"starter.exe", neu = bin + L"starter-new.exe", was = bin + L"starter-old.exe"; std::vector<BYTE> dll, st, head(pk::SLOT_AT); if (!Slurp(bin + L"starter.dll", dll) || dll.size() > pk::SLOT_MAX) { Log(L"online deel voor bijwerken ontbreekt"); return 2; }
    HANDLE f = INVALID_HANDLE_VALUE; for (int i = 0; i < 20 && (f = CreateFileW(exe.c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0)) == INVALID_HANDLE_VALUE; i++) Sleep(250);
    if (f == INVALID_HANDLE_VALUE) { Log(L"kan de .exe niet openen om te schrijven (%lu): in gebruik of alleen-lezen", GetLastError()); return 1; }
    int res = 2; pk::Entry e[32]; pk::Slot s[2];
    if (!pk::Table(f, e, 32) || e[0].off < pk::HEAD || !pk::ReadAt(f, 0, head.data(), pk::SLOT_AT)) Log(L"onbekende indeling van de .exe");
    else if (!Save(was, head.data(), pk::SLOT_AT) || !CopyFileW(me.c_str(), neu.c_str(), FALSE)) Log(L"tijdelijke bestanden mislukt (%lu)", GetLastError());
    else {
        if (!Icon(was, neu)) { Log(L"icoon overnemen mislukt (%lu)", GetLastError()); CopyFileW(me.c_str(), neu.c_str(), FALSE); }
        if (!Slurp(neu, st) || st.size() > pk::SLOT_AT || st.size() < 1024) Log(L"nieuwe starter past niet");
        else {
            int i = pk::ReadSlot(f, 0, s[0]) && !strcmp(s[0].ver, old) ? 1 : 0; DWORD o = pk::SLOT_AT + i * pk::SLOT_SIZE; pk::Slot n = {}; memcpy(n.magic, "FO2SLOT1", 8); strcpy_s(n.ver, FO2_VERSION); n.size = (DWORD)dll.size(); n.hash = Hash(dll.data(), dll.size());
            st.resize(pk::SLOT_AT); // oude resten van de vorige starter wissen
            if (!Put(f, o + sizeof n, dll.data(), n.size) || !Put(f, o, &n, sizeof n)) { Log(L"schrijven van het online deel mislukt (%lu)", GetLastError()); res = 1; }
            else if (!Put(f, 0, st.data(), pk::SLOT_AT)) { DWORD x = GetLastError(); bool b = Put(f, 0, head.data(), pk::SLOT_AT); Log(L"schrijven van de starter mislukt (%lu), oude %s", x, b ? L"teruggezet" : L"NIET teruggezet"); res = b ? 1 : 2; }
            else res = 0;
        }
    }
    CloseHandle(f); DeleteFileW(neu.c_str()); DeleteFileW(was.c_str()); return res;
}
// --update-only: de oude .exe draait nog en wacht op ons. Hernoem hem, kopieer terug en werk die kopie bij, zodat de oude op ons kan wachten en de uitslag doorgeven.
static bool WriteSync(const W& exe, const char* old) {
    W bak = exe + L".old"; DeleteFileW(bak.c_str()); bool renamed = false;
    for (int i = 0; i < 20; i++) { if (MoveFileExW(exe.c_str(), bak.c_str(), MOVEFILE_REPLACE_EXISTING)) { renamed = true; break; } Sleep(100); }
    if (!renamed) { Log(L"kan de .exe niet hernoemen voor bijwerken (%lu)", GetLastError()); return false; }
    if (!CopyFileW(bak.c_str(), exe.c_str(), FALSE)) { DWORD x = GetLastError(); MoveFileExW(bak.c_str(), exe.c_str(), MOVEFILE_REPLACE_EXISTING); Log(L"kopieren van de .exe voor bijwerken mislukt (%lu)", x); return false; }
    if (Write(exe, old) != 0) { CopyFileW(bak.c_str(), exe.c_str(), FALSE); Log(L"schrijven naar de .exe mislukt (alleen-lezen of in gebruik)"); return false; }
    return true;
}
// Draait als hulpje uit My Games\...\bin. Start na afloop altijd de ene .exe weer, gelukt of niet (behalve bij --update-only).
static int Apply(const W& exe, const wchar_t* args, bool only) {
    bool sync = GetEnvironmentVariableW(L"FO2_APPLY_SYNC", 0, 0) != 0;
    if (!sync) { wchar_t b[64] = L"0"; GetEnvironmentVariableW(L"FO2_APPLY_PID", b, 64); if (HANDLE p = OpenProcess(SYNCHRONIZE, FALSE, _wtoi(b))) { WaitForSingleObject(p, 15000); CloseHandle(p); } }
    char old[64] = ""; GetEnvironmentVariableA("FO2_APPLY_OLD", old, 64);
    bool ok = false, cached = false;
    if (sync) { DWORD at = GetFileAttributesW(exe.c_str()); bool ro = at != INVALID_FILE_ATTRIBUTES && (at & FILE_ATTRIBUTE_READONLY); if ((!ro && WriteSync(exe, old))) ok = true; else if (Cache()) { ok = cached = true; } }
    else { int r = Write(exe, old); if (r == 0) ok = true; else if (r == 1 && Cache()) { ok = cached = true; } }
    if (ok) { Save(g_home + L"\\version.txt", (const BYTE*)FO2_VERSION, sizeof FO2_VERSION - 1); if (!cached) DropCache(); }
    Log(ok ? (cached ? L"bijgewerkt naar %hs (cache, .exe niet schrijfbaar)" : L"bijgewerkt naar %hs") : L"bijwerken naar %hs mislukt, oude versie blijft", FO2_VERSION);
    for (const wchar_t* n : {L"FO2_APPLY", L"FO2_APPLY_PID", L"FO2_APPLY_OLD", L"FO2_APPLY_SYNC"}) SetEnvironmentVariableW(n, 0);
    DeleteFileW((g_home + L"\\bin\\starter.dll").c_str()); DeleteFileW((g_home + L"\\bin\\starter-new.exe").c_str()); DeleteFileW((g_home + L"\\bin\\starter-old.exe").c_str());
    if (only) return ok ? 0 : 1;
    SetEnvironmentVariableW(L"FO2_UPDATED", L"1"); return Run(exe, args) ? 0 : Fail(L"Cannot start the game after the update");
}
}
