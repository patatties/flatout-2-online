// Test-hook voor FlatOut2.exe (GOG, v1.2): stil, zonder invoer over te nemen, met logging.
#define FD_SETSIZE 512
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <mmsystem.h>
#include <d3d9.h>
#include <iphlpapi.h>
#include <stdio.h>
#include <stdarg.h>
#include <share.h>

static FILE* g_log; static CRITICAL_SECTION g_cs; static DWORD g_t0;
static char g_dir[MAX_PATH]; static bool g_test; // FO2_TEST: stil, buiten beeld, zonder echte invoer. Anders: gewoon spelen.
static void L(const char* f, ...) {
    if (!g_log) return;
    EnterCriticalSection(&g_cs);
    fprintf(g_log, "%7lu ", GetTickCount() - g_t0);
    va_list a; va_start(a, f); vfprintf(g_log, f, a); va_end(a);
    fputc('\n', g_log); fflush(g_log);
    LeaveCriticalSection(&g_cs);
}
static void* Iat(const char* dll, const char* name, WORD ord, void* repl) {
    BYTE* b = (BYTE*)GetModuleHandleA(0);
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(b + ((IMAGE_DOS_HEADER*)b)->e_lfanew);
    IMAGE_IMPORT_DESCRIPTOR* d = (IMAGE_IMPORT_DESCRIPTOR*)(b + nt->OptionalHeader.DataDirectory[1].VirtualAddress);
    for (; d->Name; d++) {
        if (_stricmp((char*)b + d->Name, dll)) continue;
        IMAGE_THUNK_DATA* n = (IMAGE_THUNK_DATA*)(b + d->OriginalFirstThunk), *t = (IMAGE_THUNK_DATA*)(b + d->FirstThunk);
        for (; n->u1.AddressOfData; n++, t++) {
            bool hit = IMAGE_SNAP_BY_ORDINAL(n->u1.Ordinal) ? (ord && IMAGE_ORDINAL(n->u1.Ordinal) == ord)
                : (name && !strcmp((char*)((IMAGE_IMPORT_BY_NAME*)(b + n->u1.AddressOfData))->Name, name));
            if (!hit) continue;
            DWORD o; VirtualProtect(&t->u1.Function, 4, PAGE_READWRITE, &o);
            void* old = (void*)t->u1.Function; t->u1.Function = (DWORD)repl;
            VirtualProtect(&t->u1.Function, 4, o, &o); return old;
        }
    }
    L("IAT niet gevonden: %s %s %u", dll, name ? name : "", ord); return 0;
}
#include "vfs.h"
#include "version.h"
#include "twofly.h"
#include "lua.h"
static void* Vt(void* obj, int i, void* repl) {
    void** v = *(void***)obj; if (v[i] == repl) return 0;
    DWORD o; VirtualProtect(v + i, 4, PAGE_READWRITE, &o); void* old = v[i]; v[i] = repl; VirtualProtect(v + i, 4, o, &o); return old;
}
// Logt de aanroepers in de exe van de huidige thread.
static void Trace(const char* w) {
    DWORD st[1024]; MEMORY_BASIC_INFORMATION m; DWORD* sp = (DWORD*)&st[0]; char o[700] = ""; int q = 0; VirtualQuery(sp, &m, sizeof m);
    DWORD* end = (DWORD*)((BYTE*)m.BaseAddress + m.RegionSize);
    for (DWORD* s = sp + 1024; s < end && s < sp + 5000 && q < 40; s++) { DWORD a = *s; if (a < 0x401010 || a >= 0x651000) continue; BYTE* p = (BYTE*)a;
        if (p[-5] == 0xE8 || (p[-6] == 0xFF && (p[-5] & 0x38) == 0x10) || (p[-2] == 0xFF && (p[-1] & 0x38) == 0x10) || (p[-3] == 0xFF && (p[-2] & 0x38) == 0x10)) { sprintf_s(o + strlen(o), 16, " %06lX", a); q++; } }
    L("%s t=%lu:%s", w, GetCurrentThreadId(), o);
}
// ---- geluid uit
// FMOD heeft minstens een apparaat nodig (anders crasht de instellingencode), dus een nep-waveOut die alleen de tijd bijhoudt.
static UINT WINAPI h_NumDevs() { return 1; }
static UINT WINAPI h_NoDevs() { return 0; }
static MMRESULT WINAPI h_inOpen(void*, UINT, void*, DWORD, DWORD, DWORD) { return MMSYSERR_NODRIVER; }
static DWORD g_wRate = 176400, g_wT0; static ULONGLONG g_wSent;
static MMRESULT WINAPI h_outCaps(UINT_PTR, WAVEOUTCAPSA* c, UINT n) { WAVEOUTCAPSA k = {}; k.vDriverVersion = 0x500; strcpy_s(k.szPname, "Stil"); k.dwFormats = 0xFFF; k.wChannels = 2; k.dwSupport = WAVECAPS_SAMPLEACCURATE | WAVECAPS_VOLUME; memcpy(c, &k, min(n, (UINT)sizeof k)); return 0; }
static MMRESULT WINAPI h_waveOpen(HWAVEOUT* h, UINT, WAVEFORMATEX* f, DWORD, DWORD, DWORD fl) { L("waveOutOpen (stil) %lu Hz", f ? f->nSamplesPerSec : 0); if (fl & WAVE_FORMAT_QUERY) return 0; if (f) g_wRate = f->nAvgBytesPerSec; if (h) *h = (HWAVEOUT)0x5117; g_wT0 = timeGetTime(); g_wSent = 0; return 0; }
static MMRESULT WINAPI h_ok1(HWAVEOUT) { return 0; }
static MMRESULT WINAPI h_outReset(HWAVEOUT) { g_wT0 = timeGetTime(); g_wSent = 0; return 0; }
static MMRESULT WINAPI h_prep(HWAVEOUT, WAVEHDR* w, UINT) { w->dwFlags |= WHDR_PREPARED; return 0; }
static MMRESULT WINAPI h_unprep(HWAVEOUT, WAVEHDR* w, UINT) { w->dwFlags &= ~WHDR_PREPARED; return 0; }
static MMRESULT WINAPI h_write(HWAVEOUT, WAVEHDR* w, UINT) { g_wSent += w->dwBufferLength; w->dwFlags |= WHDR_DONE; return 0; }
static MMRESULT WINAPI h_pos(HWAVEOUT, MMTIME* m, UINT) { DWORD b = (DWORD)((ULONGLONG)(timeGetTime() - g_wT0) * g_wRate / 1000) & ~3u; if (m->wType == TIME_SAMPLES) m->u.sample = b / 4; else { m->wType = TIME_BYTES; m->u.cb = b; } return 0; }
static HMODULE (WINAPI* o_LoadLibraryA)(LPCSTR);
static HMODULE WINAPI h_LoadLibraryA(LPCSTR n) {
    L("LoadLibrary %s", n);
    if (n && (!_stricmp(n, "dsound.dll") || !_stricmp(n, "dsound3d.dll"))) { SetLastError(ERROR_MOD_NOT_FOUND); return 0; }
    return o_LoadLibraryA(n);
}
static HRESULT (WINAPI* o_CoCreate)(REFCLSID, LPUNKNOWN, DWORD, REFIID, void**);
static HRESULT WINAPI h_CoCreate(REFCLSID c, LPUNKNOWN u, DWORD x, REFIID i, void** p) {
    static const GUID ds8 = {0x3901cc3f,0x84b5,0x4fa4,{0xba,0x35,0xaa,0x81,0x72,0xb8,0xa0,0x9b}};
    static const GUID ds = {0x47d4d946,0x62e8,0x11cf,{0x93,0xbc,0x44,0x45,0x53,0x54,0,0}};
    bool snd = c == ds8 || c == ds;
    L("CoCreate %08lX%s", c.Data1, snd ? " (geluid, geweigerd)" : "");
    if (snd) { *p = 0; return REGDB_E_CLASSNOTREG; }
    return o_CoCreate(c, u, x, i, p);
}
// ---- vensters
// Wel een handle teruggeven: bij 0 stopt het spel met "Unable to hook keyboard".
static HOOKPROC g_kbd;
static HHOOK WINAPI h_SetHook(int id, HOOKPROC f, HINSTANCE, DWORD) { if (id == WH_KEYBOARD) g_kbd = f; L("SetWindowsHookEx %d genegeerd", id); return (HHOOK)0x5118; }
static BOOL WINAPI h_Unhook(HHOOK) { return TRUE; }
static int WINAPI h_MsgBox(HWND, LPCSTR t, LPCSTR c, UINT f) { L("MESSAGEBOX [%s] %s", c, t); return (f & 0xF) == MB_YESNO ? IDNO : IDOK; }
// Instellingenvenster bij de eerste start: meteen OK met de standaardwaarden, zonder het te tonen.
static INT_PTR WINAPI h_Dlg(HINSTANCE, LPCSTR t, HWND, DLGPROC, LPARAM) { L("DIALOG %p overgeslagen (OK)", t); return 1; }
static HWND g_wnd;
static HWND (WINAPI* o_CreateWindow)(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
static HWND WINAPI h_CreateWindow(DWORD ex, LPCSTR c, LPCSTR n, DWORD st, int x, int y, int w, int h, HWND p, HMENU m, HINSTANCE i, LPVOID l) {
    // Buiten beeld, niet in de taakbalk en nooit actief.
    HWND r = o_CreateWindow(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, c, n, WS_POPUP, -20000, -20000, w > 0 ? w : 1024, h > 0 ? h : 768, p, m, i, l);
    L("CreateWindow %s stijl %08lX %dx%d op %d,%d -> %p", HIWORD(c) ? c : "#", st, w, h, x, y, r); if (!g_wnd) g_wnd = r; PostMessageA(r, WM_SIZE, SIZE_RESTORED, MAKELONG(w, h)); PostMessageA(r, WM_ACTIVATEAPP, 1, 0); return r; // het spel wacht op "actief"
}
static BOOL (WINAPI* o_ShowWindow)(HWND, int);
static BOOL WINAPI h_ShowWindow(HWND w, int c) { return o_ShowWindow(w, c == SW_HIDE ? c : SW_SHOWNOACTIVATE); }
static HWND WINAPI h_SetFocus(HWND) { return 0; }
static HWND WINAPI h_GetFg() { return g_wnd; }
static int WINAPI h_ShowCursor(BOOL b) { return b ? 0 : -1; }
static HCURSOR WINAPI h_SetCursor(HCURSOR) { return 0; }
static SHORT WINAPI h_KeyState(int) { return 0; }
// DirectInput: nooit exclusief en altijd leeg, zodat toetsen en muis van de gebruiker van de gebruiker blijven.
static HRESULT (WINAPI* o_Coop)(void*, HWND, DWORD);
static HRESULT WINAPI h_Coop(void* d, HWND w, DWORD) { return o_Coop(d, w, 2 | 8); }
static HRESULT (WINAPI* o_State)(void*, DWORD, void*);
static HRESULT WINAPI h_State(void* d, DWORD n, void* b) { HRESULT r = o_State(d, n, b); memset(b, 0, n); return r; }
static HRESULT (WINAPI* o_Data)(void*, DWORD, void*, DWORD*, DWORD);
static HRESULT WINAPI h_Data(void* d, DWORD s, void* b, DWORD* n, DWORD f) { HRESULT r = o_Data(d, s, b, n, f); if (n) *n = 0; return r; }
static HRESULT (WINAPI* o_DICreateDevice)(void*, REFGUID, void**, void*);
static HRESULT WINAPI h_DICreateDevice(void* d, REFGUID g, void** o, void* u) {
    HRESULT r = o_DICreateDevice(d, g, o, u); L("DirectInput-apparaat %08lX -> %08lX", g.Data1, r);
    if (SUCCEEDED(r)) { void* v; if ((v = Vt(*o, 13, h_Coop))) *(void**)&o_Coop = v; if ((v = Vt(*o, 9, h_State))) *(void**)&o_State = v; if ((v = Vt(*o, 10, h_Data))) *(void**)&o_Data = v; }
    return r;
}
static HRESULT (WINAPI* o_DI8)(HINSTANCE, DWORD, REFIID, void**, void*);
static HRESULT WINAPI h_DI8(HINSTANCE h, DWORD v, REFIID i, void** o, void* u) {
    HRESULT r = o_DI8(h, v, i, o, u); L("DirectInput8Create %08lX", r);
    if (SUCCEEDED(r)) { void* q = Vt(*o, 3, h_DICreateDevice); if (q) *(void**)&o_DICreateDevice = q; } return r;
}
static FARPROC (WINAPI* o_GPA)(HMODULE, LPCSTR);
// De speler-id is het MAC-adres (GetAdaptersInfo). Twee kopieen op een pc hebben daardoor dezelfde id en de host weigert de tweede;
// met FO2_LOOP krijgt elke kopie daarom een eigen adres.
static int LoopNr() { char v[8]; return GetEnvironmentVariableA("FO2_LOOP", v, 8) ? atoi(v) : 0; }
static bool StId(); static void StMac(BYTE*); // met Steam: uniek per account
static DWORD (WINAPI* o_Adapters)(BYTE*, PULONG);
static DWORD WINAPI h_Adapters(BYTE* a, PULONG n) { DWORD r = o_Adapters(a, n); int k = LoopNr(); bool sm = r || !a ? false : StId(); if (!r && a && (k || sm)) for (IP_ADAPTER_INFO* p = (IP_ADAPTER_INFO*)a; p; p = p->Next) if (p->AddressLength == 6) { BYTE m[6] = {2, 0xF0, 2, 0, 0, (BYTE)k}; if (sm) StMac(m); memcpy(p->Address, m, 6); } L("GetAdaptersInfo -> %lu, eigen adres %d", r, k); return r; }
static FARPROC WINAPI h_GPA(HMODULE m, LPCSTR n) { if ((DWORD)n > 0xFFFF && !strcmp(n, "GetAdaptersInfo")) { *(void**)&o_Adapters = (void*)o_GPA(m, n); return o_Adapters ? (FARPROC)h_Adapters : 0; }
    FARPROC f = o_GPA(m, n);
    // De C-runtime haalt MessageBoxA zelf op voor foutmeldingen; die zou onzichtbaar blijven wachten.
    if (f && HIWORD(n) && !strcmp(n, "MessageBoxA")) return (FARPROC)h_MsgBox;
    if (f && HIWORD(n) && !strcmp(n, "DirectInput8Create")) { *(void**)&o_DI8 = (void*)f; return (FARPROC)h_DI8; } return f;
}
#include "wide.h"
// ---- Direct3D: altijd venster, plus schermafdruk
static void StGo();
static HRESULT (WINAPI* o_CreateDevice)(IDirect3D9*, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS*, IDirect3DDevice9**);
static HRESULT (WINAPI* o_Reset)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
static void Win(D3DPRESENT_PARAMETERS* p) { if (!g_test) return;
    L("present %ux%u fmt=%d windowed=%d", p->BackBufferWidth, p->BackBufferHeight, p->BackBufferFormat, p->Windowed);
    p->Windowed = TRUE; p->FullScreen_RefreshRateInHz = 0; p->PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
}
static HRESULT WINAPI h_Reset(IDirect3DDevice9* d, D3DPRESENT_PARAMETERS* p) { Win(p); HRESULT r = o_Reset(d, p); L("Reset %08lX", r); return r; }
static void Shot(IDirect3DDevice9* d) {
    IDirect3DSurface9 *bb = 0, *rt = 0, *s = 0; D3DSURFACE_DESC q; D3DLOCKED_RECT k;
    if (FAILED(d->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb))) return;
    bb->GetDesc(&q);
    if (SUCCEEDED(d->CreateRenderTarget(q.Width, q.Height, D3DFMT_X8R8G8B8, D3DMULTISAMPLE_NONE, 0, FALSE, &rt, 0)) &&
        SUCCEEDED(d->StretchRect(bb, 0, rt, 0, D3DTEXF_NONE)) &&
        SUCCEEDED(d->CreateOffscreenPlainSurface(q.Width, q.Height, D3DFMT_X8R8G8B8, D3DPOOL_SYSTEMMEM, &s, 0)) &&
        SUCCEEDED(d->GetRenderTargetData(rt, s)) && SUCCEEDED(s->LockRect(&k, 0, D3DLOCK_READONLY))) {
        char p[MAX_PATH]; static int n; sprintf_s(p, "%s\\shot%02d.bmp", g_dir, n++ % 60);
        FILE* f; if (!fopen_s(&f, p, "wb")) {
            BITMAPFILEHEADER h = {0x4D42, 54 + q.Width * q.Height * 4, 0, 0, 54};
            BITMAPINFOHEADER i = {40, (LONG)q.Width, -(LONG)q.Height, 1, 32};
            fwrite(&h, 1, 14, f); fwrite(&i, 1, 40, f);
            for (UINT y = 0; y < q.Height; y++) fwrite((BYTE*)k.pBits + y * k.Pitch, 4, q.Width, f);
            fclose(f); L("schermafdruk %s", p);
        }
        s->UnlockRect();
    }
    if (s) s->Release(); if (rt) rt->Release(); bb->Release();
}
extern volatile LONG g_frames;
static void Shot(IDirect3DDevice9* d);
// Bediening voor tests: cmd.txt in de spelmap, per regel "key <hex vk>", "down/up <hex vk>" (ingedrukt houden), "text <tekst>", "wait <ms>" of "shot". De toetsen gaan
// rechtstreeks naar de toetsenbordfunctie van dit spel; Windows en de gebruiker merken er niets van.
static void Key(int vk, bool up) { if (g_kbd) g_kbd(HC_ACTION, vk, 1 | (MapVirtualKeyA(vk, 0) << 16) | (up ? 0xC0000000 : 0)); }
static bool g_traceOn;
static void Script(IDirect3DDevice9* d) {
    static char q[4096]; static DWORD next; static int down; DWORD now = GetTickCount();
    if ((int)(now - next) < 0) return;
    if (down) { Key(down, true); down = 0; next = now + 120; return; }
    if (!*q) {
        next = now + 100; char p[MAX_PATH]; sprintf_s(p, "%s\\cmd.txt", g_dir);
        FILE* f = _fsopen(p, "rb", _SH_DENYRW); if (!f) return;
        size_t n = fread(q, 1, sizeof q - 1, f); q[n] = 0; fclose(f); DeleteFileA(p); if (!*q) return;
    }
    char line[256]; char* e = strpbrk(q, "\r\n"); size_t n = e ? e - q : strlen(q); strncpy_s(line, q, min(n, (size_t)255));
    char* r = q + n; while (*r == '\r' || *r == '\n') r++;
    if (!strncmp(line, "text ", 5) && line[5]) { SHORT k = VkKeyScanA(line[5]); down = k & 0xFF; Key(down, false); next = now + 80; memmove(q + 5, q + 6, strlen(q + 6) + 1); return; }
    memmove(q, r, strlen(r) + 1); if (!*line) return; L("cmd: %s", line);
    if (!strncmp(line, "key ", 4)) { down = strtol(line + 4, 0, 16); Key(down, false); next = now + 80; }
    else if (!strncmp(line, "down ", 5)) Key(strtol(line + 5, 0, 16), false);
    else if (!strncmp(line, "up ", 3)) Key(strtol(line + 3, 0, 16), true);
    else if (!strncmp(line, "wait ", 5)) next = now + atoi(line + 5);
    else if (!strcmp(line, "shot")) Shot(d);
    else if (!strcmp(line, "trace")) g_traceOn = true;
    else if (!strncmp(line, "dump ", 5)) { char p[MAX_PATH]; sprintf_s(p, "%s\\%s.mem", g_dir, line + 5); FILE* f = _fsopen(p, "wb", 0x20); if (f) { fwrite((void*)0x681000, 1, 0x903000 - 0x681000, f); fclose(f); } }
}
#include "trace.h"
#include "menu.h"
static void Frame(IDirect3DDevice9* d) { wd::Present(d); DrawVersion(d); if (!g_test) { InterlockedIncrement(&g_frames); return; }
    static DWORD last, frames; frames++; InterlockedIncrement(&g_frames); Script(d); if (g_traceOn) { g_traceOn = false; tr::g_on = 1; } tr::Frame(d);
    if (GetTickCount() - last > 30000) { L("frames %lu", frames); frames = 0; last = GetTickCount(); }
    Sleep(5);
}
// Direct3D wisselt de functietabel van het apparaat na CreateDevice, dus een haak in de tabel wordt overgeslagen.
// Daarom wordt de enige Present-aanroep van het spel (0x5A6180) omgeleid; Reset wordt per frame opnieuw gehaakt.
static HRESULT WINAPI g_Present(IDirect3DDevice9* d, const RECT* a, const RECT* b, HWND w, const RGNDATA* r) {
    void* v = Vt(d, 16, h_Reset); if (v) *(void**)&o_Reset = v;
    Frame(d); return d->Present(a, b, w, r);
}
static HRESULT WINAPI h_CreateDevice(IDirect3D9* t, UINT a, D3DDEVTYPE y, HWND w, DWORD f, D3DPRESENT_PARAMETERS* p, IDirect3DDevice9** o) {
    Win(p); HRESULT r = o_CreateDevice(t, a, y, w, f, p, o); L("CreateDevice %08lX", r); if (SUCCEEDED(r)) StGo();
    if (SUCCEEDED(r)) { void* v; if ((v = Vt(*o, 16, h_Reset))) *(void**)&o_Reset = v; }
    return r;
}
static IDirect3D9* (WINAPI* o_D3D)(UINT);
static IDirect3D9* WINAPI h_D3D(UINT v) {
    IDirect3D9* d = o_D3D(v); L("Direct3DCreate9 %p", d);
    if (d) { wd::D3D(d); void* q = Vt(d, 16, h_CreateDevice); if (q) *(void**)&o_CreateDevice = q; } return d;
}
// ---- netwerk: alleen loggen
static const char* A(const sockaddr* s, char* b) {
    if (!s) return "-"; const sockaddr_in* i = (const sockaddr_in*)s; const BYTE* p = (const BYTE*)&i->sin_addr;
    sprintf_s(b, 32, "%u.%u.%u.%u:%u", p[0], p[1], p[2], p[3], (p[0], ntohs(i->sin_port))); return b;
}
static void Dump(const char* w, SOCKET s, const char* a, const char* d, int n) { if (!g_test) return;
    static LONG cnt; LONG c = InterlockedIncrement(&cnt); if (c > 400 && c % 200) return;
    char h[300] = ""; for (int i = 0; i < n && i < 120; i++) sprintf_s(h + i * 2, 4, "%02X", (BYTE)d[i]);
    L("%s s=%u %s len=%d %s", w, (unsigned)s, a, n, h);
}
// Twee kopieen op een pc: FO2_LOOP=n geeft deze kopie een eigen adres 127.0.0.n, want de poorten 23756/23757 liggen vast. Gebruik n = 2 t/m 5: 127.0.0.1 slaat het spel over (0x5026D9).
// Een broadcast gaat dan naar 127.0.0.2 t/m .5, behalve naar onszelf.
static int g_loop;
#include "steam.h"
static void StGo() { if (st::g_go) SetEvent(st::g_go); }
static bool StId() { return st::On(); }
static void StMac(BYTE* m) { *(DWORD*)(m + 2) = (DWORD)st::g_self; }
// Het spel ziet 10.77.0.n (het behandelt alleen 10.x, 172.16.x en 192.168.x als LAN); op de draad is dat 127.0.0.n.
static const DWORD VNET = 0x0A4D0000;
static void ToGame(sockaddr* a) { if ((!g_loop && !st::g_mode) || !a) return; DWORD& x = ((sockaddr_in*)a)->sin_addr.s_addr; if ((ntohl(x) & 0xFFFFFF00) == 0x7F000000) x = htonl(VNET | (ntohl(x) & 0xFF)); else if ((ntohl(x) & 0xFFFF0000) == st::WNETS) x = htonl(VNET | (ntohl(x) & 0xFFFF)); }
static const sockaddr* ToWire(const sockaddr* a, sockaddr_in& z) { if ((!g_loop && !st::g_mode) || !a) return a; z = *(const sockaddr_in*)a; DWORD x = ntohl(z.sin_addr.s_addr); if (st::g_mode && (x & 0xFFFF0000) == VNET && (x & 0xFF00)) { z.sin_addr.s_addr = htonl(st::WNETS | (x & 0xFFFF)); return (const sockaddr*)&z; } if (st::g_mode == 1 || (x & 0xFFFFFF00) != VNET) return a; z.sin_addr.s_addr = htonl(0x7F000000 | (x & 0xFF)); return (const sockaddr*)&z; }
static bool Bcast(const sockaddr* a) { return g_loop && a && ((const sockaddr_in*)a)->sin_addr.s_addr == INADDR_BROADCAST; }
static sockaddr_in Loop(const sockaddr* a, int n) { sockaddr_in i = *(const sockaddr_in*)a; i.sin_addr.s_addr = htonl(0x7F000000 | n); return i; }
static int (WINAPI* o_bind)(SOCKET, const sockaddr*, int);
static int WINAPI h_bind(SOCKET s, const sockaddr* a, int n) { char b[32]; sockaddr_in z; if (g_loop && a && !((const sockaddr_in*)a)->sin_addr.s_addr) { z = Loop(a, g_loop); a = (sockaddr*)&z; } int r = o_bind(s, a, n); int e = WSAGetLastError(); L("bind s=%u %s -> %d (%d)", (unsigned)s, A(a, b), r, r ? e : 0); WSASetLastError(e); return r; }
static SOCKET (WINAPI* o_socket)(int, int, int);
static SOCKET WINAPI h_socket(int a, int t, int p) { SOCKET s = o_socket(a, t, p); L("socket type=%d proto=%d -> %u", t, p, (unsigned)s); return s; }
static int (WINAPI* o_sso)(SOCKET, int, int, const char*, int);
static int WINAPI h_sso(SOCKET s, int l, int o, const char* v, int n) { int r = o_sso(s, l, o, v, n); L("setsockopt s=%u %x/%x=%d -> %d", (unsigned)s, l, o, n >= 4 ? *(int*)v : 0, r); return r; }
// ---- TwoFly: -join lan:<ip> stuurt de zoekvraag alleen naar het doel; -password: de meedoener stuurt een bewijs (FO2AUTH1 + hash) mee,
// de host laat pakketten van adressen zonder geldig bewijs niet door (het spel krijgt ze onleesbaar en negeert ze).
static int (WINAPI* o_sendto)(SOCKET, const char*, int, int, const sockaddr*, int);
static bool JoinTo(const sockaddr* a, sockaddr_in& z) { if (tf::g_join != 1 || !a || ((const sockaddr_in*)a)->sin_addr.s_addr != INADDR_BROADCAST) return false; z = *(const sockaddr_in*)a; z.sin_addr.s_addr = htonl(tf::g_joinIp); return true; }
static void PwOut(SOCKET s, const sockaddr* w) {
    if (!tf::g_pw || tf::g_host || !w) return; static struct { DWORD ip; WORD port; DWORD t; } seen[32]; static int k; const sockaddr_in* i = (const sockaddr_in*)w; DWORD now = GetTickCount(); int f = -1;
    for (int j = 0; j < 32; j++) if (seen[j].ip == i->sin_addr.s_addr && seen[j].port == i->sin_port) f = j;
    if (f >= 0 && now - seen[f].t < 1000) return; if (f < 0) f = k++ % 32; seen[f] = {i->sin_addr.s_addr, i->sin_port, now};
    char p[16]; memcpy(p, "FO2AUTH1", 8); memcpy(p + 8, &tf::g_pwHash, 8); o_sendto(s, p, 16, 0, w, sizeof(sockaddr_in));
}
static void PwIn(char* d, int n, const sockaddr* a) {
    if (!tf::g_pw || !tf::g_host || !a || n <= 0) return; static DWORD ok[64], bad[64]; static int nok, nbad; DWORD ip = ntohl(((const sockaddr_in*)a)->sin_addr.s_addr);
    if (n == 16 && !memcmp(d, "FO2AUTH1", 8)) { bool good = !memcmp(d + 8, &tf::g_pwHash, 8); bool known = false; for (int i = 0; i < nok; i++) known |= ok[i] == ip;
        if (good && !known && nok < 64) { ok[nok++] = ip; L("twofly: juist wachtwoord van %lu.%lu.%lu.%lu", ip >> 24, ip >> 16 & 255, ip >> 8 & 255, ip & 255); }
        if (!good) L("twofly: verkeerd wachtwoord van %lu.%lu.%lu.%lu", ip >> 24, ip >> 16 & 255, ip >> 8 & 255, ip & 255); memset(d, 0, n); return; }
    if (ip >> 24 == 127 || ip == (0x0A4D0000u | g_loop) || ip == st::g_selfIp || ip == (st::VNETS | 0xFF01)) return; // wijzelf en de eigen peiling
    for (int i = 0; i < nok; i++) if (ok[i] == ip) return;
    bool told = false; for (int i = 0; i < nbad; i++) told |= bad[i] == ip; if (!told && nbad < 64) { bad[nbad++] = ip; L("twofly: pakket zonder wachtwoord van %lu.%lu.%lu.%lu geweigerd", ip >> 24, ip >> 16 & 255, ip >> 8 & 255, ip & 255); }
    memset(d, 0, n);
}
static int WINAPI h_sendto(SOCKET s, const char* d, int n, int f, const sockaddr* a, int l) { char b[32]; sockaddr_in jz; if (JoinTo(a, jz)) a = (const sockaddr*)&jz; if (st::g_mode && a && ((const sockaddr_in*)a)->sin_addr.s_addr == INADDR_BROADCAST) { if (st::Search(s, ntohs(((const sockaddr_in*)a)->sin_port), d, n) || st::g_mode == 2) return n; } if (Bcast(a)) { Dump("broadcast", s, A(a, b), d, n); for (int i = 2; i <= 5; i++) if (i != g_loop) { sockaddr_in z = Loop(a, i); PwOut(s, (sockaddr*)&z); o_sendto(s, d, n, f, (sockaddr*)&z, sizeof z); } return n; } sockaddr_in y; const sockaddr* wa = ToWire(a, y); PwOut(s, wa); int r = o_sendto(s, d, n, f, wa, l); int e = WSAGetLastError(); Dump("sendto", s, A(a, b), d, n); if (r < 0) L("  fout %d", e); WSASetLastError(e); return r; }
static int (WINAPI* o_recvfrom)(SOCKET, char*, int, int, sockaddr*, int*);
static int WINAPI h_recvfrom(SOCKET s, char* d, int n, int f, sockaddr* a, int* l) { char b[32]; int r = o_recvfrom(s, d, n, f, a, l); int e = WSAGetLastError(); if (r >= 0) { ToGame(a); PwIn(d, r, a); } if (r >= 0) Dump("recvfrom", s, A(a, b), d, r); WSASetLastError(e); return r; }
static int (WINAPI* o_WSASendTo)(SOCKET, LPWSABUF, DWORD, LPDWORD, DWORD, const sockaddr*, int, LPWSAOVERLAPPED, LPWSAOVERLAPPED_COMPLETION_ROUTINE);
static int WINAPI h_WSASendTo(SOCKET s, LPWSABUF w, DWORD c, LPDWORD n, DWORD f, const sockaddr* a, int l, LPWSAOVERLAPPED o, LPWSAOVERLAPPED_COMPLETION_ROUTINE r) { char b[32]; sockaddr_in jz; if (JoinTo(a, jz)) a = (const sockaddr*)&jz; Dump("WSASendTo", s, A(a, b), w->buf, w->len); sockaddr_in z; bool drop = st::g_mode && a && ((const sockaddr_in*)a)->sin_addr.s_addr == INADDR_BROADCAST && (st::Search(s, ntohs(((const sockaddr_in*)a)->sin_port), w->buf, w->len) || st::g_mode == 2); if (drop) { z = *(const sockaddr_in*)a; z.sin_port = htons((WORD)(24900 + g_loop)); z.sin_addr.s_addr = htonl(st::ProbeAddr()); a = (sockaddr*)&z; } else if (Bcast(a)) { int x = g_loop == 2 ? 3 : 2; for (int i = 2; i <= 5; i++) if (i != g_loop && i != x) { z = Loop(a, i); PwOut(s, (sockaddr*)&z); o_sendto(s, w->buf, w->len, f, (sockaddr*)&z, sizeof z); } z = Loop(a, x); a = (sockaddr*)&z; } else a = ToWire(a, z); if (!drop) PwOut(s, a); return o_WSASendTo(s, w, c, n, f, a, l, o, r); }
static struct { LPWSAOVERLAPPED o; char* b; sockaddr* a; } g_ov[16]; // lopende ontvangsten, om de inhoud te loggen
static BOOL (WINAPI* o_GOR)(SOCKET, LPWSAOVERLAPPED, LPDWORD, BOOL, LPDWORD);
static BOOL WINAPI h_GOR(SOCKET s, LPWSAOVERLAPPED o, LPDWORD n, BOOL w, LPDWORD f) { BOOL r = o_GOR(s, o, n, w, f); int e = WSAGetLastError(); if (r) for (int i = 0; i < 16; i++) if (g_ov[i].o == o) { char b[32]; ToGame(g_ov[i].a); PwIn(g_ov[i].b, *n, g_ov[i].a); Dump("ontvangen", s, A(g_ov[i].a, b), g_ov[i].b, *n); } WSASetLastError(e); return r; }
static int (WINAPI* o_WSARecvFrom)(SOCKET, LPWSABUF, DWORD, LPDWORD, LPDWORD, sockaddr*, LPINT, LPWSAOVERLAPPED, LPWSAOVERLAPPED_COMPLETION_ROUTINE);
static int WINAPI h_WSARecvFrom(SOCKET s, LPWSABUF w, DWORD c, LPDWORD n, LPDWORD f, sockaddr* a, LPINT l, LPWSAOVERLAPPED o, LPWSAOVERLAPPED_COMPLETION_ROUTINE r) { for (int i = 0; i < 16; i++) if (!g_ov[i].o || g_ov[i].o == o) { g_ov[i].o = o; g_ov[i].b = w->buf; g_ov[i].a = a; break; } int q = o_WSARecvFrom(s, w, c, n, f, a, l, o, r); if (!q) { ToGame(a); if (n) PwIn(w->buf, *n, a); char b[32]; Dump("ontvangen*", s, A(a, b), w->buf, n ? *n : 0); } return q; }
static int (WINAPI* o_connect)(SOCKET, const sockaddr*, int);
static int WINAPI h_connect(SOCKET s, const sockaddr* a, int n) { char b[32]; L("connect s=%u %s", (unsigned)s, A(a, b)); return o_connect(s, a, n); }
static hostent* (WINAPI* o_ghbn)(const char*);
static hostent* WINAPI h_ghbn(const char* n) { L("gethostbyname %s", n); Trace("  vanuit");
    if (n && strstr(n, "gamespy")) { WSASetLastError(WSAHOST_NOT_FOUND); return 0; } hostent* h = o_ghbn(n); char me[256]; if (h && st::On() && !gethostname(me, 256) && (!n || !_stricmp(n, me))) { static DWORD v[10]; static char* l[11]; int k = 0; v[k++] = htonl(st::g_selfIp); if (st::g_mode == 1) for (char** q = h->h_addr_list; *q && k < 10; q++) v[k++] = *(DWORD*)*q; for (int i = 0; i < k; i++) l[i] = (char*)&v[i]; l[k] = 0; h->h_addr_list = l; return h; } if (g_loop && h && !gethostname(me, 256) && (!n || !_stricmp(n, me)) && h->h_addr_list[0]) { *(DWORD*)h->h_addr_list[0] = htonl(VNET | g_loop); h->h_addr_list[1] = 0; } return h; }
// ---- waakhond: logt waar de threads staan zolang er geen beeld komt
#include <tlhelp32.h>
volatile LONG g_frames;
static void Where(DWORD tid) {
    HANDLE t = OpenThread(THREAD_ALL_ACCESS, FALSE, tid); if (!t) return;
    static DWORD st[2048]; SIZE_T n = 0; CONTEXT c = {}; c.ContextFlags = CONTEXT_FULL;
    if (SuspendThread(t) != (DWORD)-1) {
        if (GetThreadContext(t, &c)) { MEMORY_BASIC_INFORMATION m; if (VirtualQuery((void*)c.Esp, &m, sizeof m)) { SIZE_T k = (BYTE*)m.BaseAddress + m.RegionSize - (BYTE*)c.Esp; n = k < sizeof st ? k : sizeof st; memcpy(st, (void*)c.Esp, n); } }
        ResumeThread(t);
    }
    CloseHandle(t);
    HMODULE h = 0; char mod[MAX_PATH] = "?"; GetModuleHandleExA(6, (LPCSTR)c.Eip, &h); if (h) GetModuleFileNameA(h, mod, MAX_PATH);
    if (c.Eip == 0) return; char* b = strrchr(mod, '\\'); if (n == 0) return; L("thread %lu eip %08lX (%s+%lX) eax=%08lX ecx=%08lX esi=%08lX edi=%08lX", tid, c.Eip, b ? b + 1 : mod, c.Eip - (DWORD)h, c.Eax, c.Ecx, c.Esi, c.Edi);
    // Alleen waarden die direct na een call in de exe wijzen.
    char o[600] = ""; int q = 0;
    for (SIZE_T i = 0; i < n / 4 && q < 24; i++) { DWORD a = st[i]; if (a < 0x401010 || a >= 0x668000) continue; BYTE* p = (BYTE*)a;
        if (p[-5] == 0xE8 || (p[-6] == 0xFF && p[-5] == 0x15) || (p[-2] == 0xFF && (p[-1] & 0x38) == 0x10) || (p[-3] == 0xFF && (p[-2] & 0x38) == 0x10) || (p[-6] == 0xFF && (p[-5] & 0x38) == 0x10)) { sprintf_s(o + strlen(o), 20, " %06lX", a); q++; } }
    if (q) L("   stack:%s", o);
}
// Logt elke wijziging in de verbindingslijst van het spel (sessie op [0x8E841C], lijst op +0xD4, +0x1C..+0x20).
static DWORD WINAPI Peers(void*) {
    void* last = 0;
    char prev[600] = "";
    for (;;) { Sleep(1); char o[600] = "";
        __try {
            BYTE* s = *(BYTE**)0x8E841C; if (!s) continue; BYTE* m = *(BYTE**)(s + 0xD4); if (!m) continue;
            BYTE** a = *(BYTE***)(m + 0x1C), **b = *(BYTE***)(m + 0x20); sprintf_s(o, "n=%d", (int)(b - a)); if (a < b && *a != last) last = *a;
            for (; a < b && strlen(o) < 450; a++) { BYTE* c = *a; BYTE* ip = c + 0x2C;
                sprintf_s(o + strlen(o), 140, " [id=%d %u.%u.%u.%u dicht=%d,%d bezig=%d,%d fase=%d 6fdc=%d]", *(int*)(c + 4), ip[0], ip[1], ip[2], ip[3], c[0x6D90], c[0x6D91], c[0x6D92], c[0x6D93], *(int*)(c + 0x6FE0), *(int*)(c + 0x6FDC)); }
        } __except (1) { continue; }
        __try { static DWORD seen; BYTE* s = *(BYTE**)0x8E841C; DWORD* a = *(DWORD**)(s + 0x44), *b = *(DWORD**)(s + 0x48); DWORD k = (DWORD)(b - a) * 31 + (a < b ? *a : 0);
            if (k != seen) { seen = k; L("toelaters: %d", (int)(b - a)); for (; a < b; a++) L("   object %08lX doel %08lX functie %08lX", *a, ((DWORD*)*a)[1], ((DWORD*)*a)[2]); } } __except (1) {}
        if (strcmp(o, prev)) { strcpy_s(prev, o); L("PEERS %s", o); }
    }
    return 0;
}
// Opruimen van een verbinding (vtable 0x676550, eerste functie): log wie het doet.
static void* (__fastcall* o_PeerDel)(BYTE*, int, int);
static void* __fastcall h_PeerDel(BYTE* c, int e, int f) { L("verbinding id=%d weg, dicht=%d,%d bezig=%d,%d wacht=%u", *(int*)(c + 4), c[0x6D90], c[0x6D91], c[0x6D92], c[0x6D93], *(WORD*)(c + 0x6DA8)); Trace("  door"); return o_PeerDel(c, e, f); }
// Berichten die de sessie verwerkt (0x4E4ED0) en berichten die in een wachtrij gaan (0x504C50).
static void LogMsg(const char* w, BYTE* m) { char h[60] = ""; __try { for (int i = 0; i < 20; i++) sprintf_s(h + i * 2, 4, "%02X", m[i]); } __except (1) {} L("%s %s", w, h); }
static void __cdecl Ev(BYTE* m) { LogMsg("sessiebericht", m); }
static void __cdecl Qu(BYTE* m) { static int n; if (n++ < 100) LogMsg("wachtrij", m); }
static const DWORD k_ev = 0x4E4ED5; static const DWORD k_qu = 0x504C56;
__declspec(naked) static void EvStub() { __asm { pushad
    push dword ptr [esp+36]
    call Ev
    add esp, 4
    popad
    push ebx
    mov ebx, [esp+0xC]
    jmp k_ev } }
__declspec(naked) static void QuStub() { __asm { pushad
    push dword ptr [esp+36]
    call Qu
    add esp, 4
    popad
    push ebp
    mov ebp, esp
    and esp, -8
    jmp k_qu } }
// Toelating van een speler (0x4F3560): log op welke voorwaarde die weigert.
static BYTE (__fastcall* o_Join)(BYTE*, int, BYTE*, BYTE*);
static BYTE __fastcall h_Join(BYTE* t, int e, BYTE* in, BYTE* out) {
    BYTE r = o_Join(t, e, in, out);
    L("toelating: resultaat=%d vlag216c=%08lX in3f=%d spelers=%d vtable=%08lX", r, *(DWORD*)(t + 0x216C), in[0x3F], in[0x1E], *(DWORD*)t);
    __try { char h[200] = ""; for (int i = 0; i < 0x44; i++) sprintf_s(h + i * 2, 4, "%02X", in[i]); L("   invoer %s", h);
        if (*(WORD*)(t + 0x24) == 0xFFFF) { BYTE* s = *(BYTE**)(t + 0x20); for (int o = 0x128; o <= 0x158; o += 16) L("   plaatsen +%03X: %d %d %d %d", o, *(int*)(s + o), *(int*)(s + o + 4), *(int*)(s + o + 8), *(int*)(s + o + 12)); L("   +274=%08lX", *(DWORD*)(s + 0x274)); } else L("   handvat %08lX %08lX", *(DWORD*)(t + 0x20), *(DWORD*)(t + 0x24));
        BYTE* g = *(BYTE**)0x8E84DC; for (BYTE* a = *(BYTE**)(g + 0x54), *b = *(BYTE**)(g + 0x58); a < b; a += 0x48) L("   speler id=%08lX%08lX actief=%d", *(DWORD*)(a + 0x24), *(DWORD*)(a + 0x20), a[0x30]);
    } __except (1) { L("   (onleesbaar)"); }
    return r;
}
static void Jmp(BYTE* a, void* to) { DWORD o; VirtualProtect(a, 5, PAGE_EXECUTE_READWRITE, &o); a[0] = 0xE9; *(DWORD*)(a + 1) = (DWORD)to - (DWORD)(a + 5); VirtualProtect(a, 5, o, &o); }
static DWORD WINAPI Watch(void*) {
    LONG last = -1;
    for (int i = 0; i < 40; i++) {
        Sleep(4000); LONG f = g_frames; if (f != last && f > 0) { last = f; continue; } last = f;
        L("waakhond: geen beeld (frames %ld)", f);
        HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0); THREADENTRY32 e = {sizeof e};
        for (BOOL k = Thread32First(s, &e); k; k = Thread32Next(s, &e)) if (e.th32OwnerProcessID == GetCurrentProcessId() && e.th32ThreadID != GetCurrentThreadId()) Where(e.th32ThreadID);
        CloseHandle(s);
    }
    return 0;
}
#define H(d, n, o, h, s) *(void**)&s = Iat(d, n, o, h)
static LONG WINAPI Crash(EXCEPTION_POINTERS* e) {
    DWORD c = e->ExceptionRecord->ExceptionCode; CONTEXT* x = e->ContextRecord;
    if (c == 0xC0000005 || c == 0xC000001D || c == 0xC0000094) { HMODULE h = 0; char m[MAX_PATH] = "?"; GetModuleHandleExA(6, (LPCSTR)x->Eip, &h); if (h) GetModuleFileNameA(h, m, MAX_PATH); char* b = strrchr(m, 92); L("EXCEPTIE %08lX op %p (%s+%lX) esp=%08lX, adres %08lX", c, e->ExceptionRecord->ExceptionAddress, b ? b + 1 : m, x->Eip - (DWORD)h, x->Esp, e->ExceptionRecord->ExceptionInformation[1]); Trace("  door"); }
    return EXCEPTION_CONTINUE_SEARCH;
}
BOOL WINAPI DllMain(HINSTANCE me, DWORD r, LPVOID) {
    if (r != DLL_PROCESS_ATTACH) return TRUE;
    InitializeCriticalSection(&g_cs); g_t0 = GetTickCount();
    GetCurrentDirectoryA(MAX_PATH, g_dir); char p[MAX_PATH]; g_test = GetEnvironmentVariableA("FO2_TEST", 0, 0) != 0; sprintf_s(p, g_test ? "%s\\spike.log" : "%s\\FlatOut2Online.log", g_dir);
    g_log = _fsopen(p, "w", 0x20); tf::Start(); L("start %s", tf::g_cmd); // zonder onze opties: het wachtwoord komt nooit in het logboek
    AddVectoredExceptionHandler(1, Crash); { char v[8]; if (GetEnvironmentVariableA("FO2_LOOP", v, 8)) g_loop = atoi(v); L("FO2_LOOP=%d", g_loop); }
    vf::Start(); lu::Start(); lu::StartUnlock(); wd::Start(); wd::StartWide();
    { char m[MAX_PATH]; GetModuleFileNameA(me, m, MAX_PATH); char* z = strrchr(m, 92); if (z) *z = 0; st::Start(m, g_loop); }
    { BYTE* a = (BYTE*)0x5A6180; static const BYTE c[] = {0x8B,0x08,0x50,0xFF,0x51,0x44}; DWORD o; if (!memcmp(a, c, 6)) { VirtualProtect(a, 6, PAGE_EXECUTE_READWRITE, &o); a[0] = 0x50; a[1] = 0xE8; *(DWORD*)(a + 2) = (DWORD)g_Present - (DWORD)(a + 6); VirtualProtect(a, 6, o, &o); } else L("Present-plek niet herkend"); }
    if (g_test) {
    // FSOUND_SetOutput(-1 = automatisch) kiest altijd waveOut, dat hieronder stil is gemaakt.
    { static const BYTE c[] = {0xB8,1,0,0,0,0xEB,0x0A}; DWORD o; BYTE* a = (BYTE*)0x619E33; if (*a == 0xE8) { VirtualProtect(a, 7, PAGE_EXECUTE_READWRITE, &o); memcpy(a, c, 7); VirtualProtect(a, 7, o, &o); } else L("onbekende exe"); }
    // Introfilms overslaan (0x4C8520 speelt er een af, een argument).
    { BYTE* a = (BYTE*)0x4C8520; DWORD o; if (a[0] == 0x83 && a[2] == 0x24) { VirtualProtect(a, 3, PAGE_EXECUTE_READWRITE, &o); a[0] = 0xC2; a[1] = 4; a[2] = 0; VirtualProtect(a, 3, o, &o); } }
    { BYTE* a = (BYTE*)0x4E4ED0; if (a[0] == 0x53 && a[1] == 0x8B) Jmp(a, EvStub); a = (BYTE*)0x504C50; if (a[0] == 0x55 && a[3] == 0x83) Jmp(a, QuStub); }
    { void** v = (void**)0x676550; DWORD o; VirtualProtect(v, 4, PAGE_READWRITE, &o); *(void**)&o_PeerDel = *v; *v = h_PeerDel; VirtualProtect(v, 4, o, &o); }
    { void** v = (void**)0x674BF8; DWORD o; if ((DWORD)*v == 0x4F3560) { VirtualProtect(v, 4, PAGE_READWRITE, &o); *(void**)&o_Join = *v; *v = h_Join; VirtualProtect(v, 4, o, &o); } else L("toelating niet herkend"); }
    }
    void* x;
    if (g_test) {
    H("WINMM.dll", "waveOutGetNumDevs", 0, h_NumDevs, x); H("WINMM.dll", "waveInGetNumDevs", 0, h_NoDevs, x); H("WINMM.dll", "waveOutGetDevCapsA", 0, h_outCaps, x); H("WINMM.dll", "waveOutClose", 0, h_ok1, x); H("WINMM.dll", "waveOutReset", 0, h_outReset, x); H("WINMM.dll", "waveOutPrepareHeader", 0, h_prep, x); H("WINMM.dll", "waveOutUnprepareHeader", 0, h_unprep, x); H("WINMM.dll", "waveOutWrite", 0, h_write, x); H("WINMM.dll", "waveOutGetPosition", 0, h_pos, x);
    H("WINMM.dll", "waveOutOpen", 0, h_waveOpen, x); H("WINMM.dll", "waveInOpen", 0, h_inOpen, x);
    H("KERNEL32.dll", "LoadLibraryA", 0, h_LoadLibraryA, o_LoadLibraryA); H("ole32.dll", "CoCreateInstance", 0, h_CoCreate, o_CoCreate);
    H("USER32.dll", "SetWindowsHookExA", 0, h_SetHook, x); H("USER32.dll", "UnhookWindowsHookEx", 0, h_Unhook, x); H("USER32.dll", "MessageBoxA", 0, h_MsgBox, x);
    H("USER32.dll", "DialogBoxParamA", 0, h_Dlg, x); H("KERNEL32.dll", "GetProcAddress", 0, h_GPA, o_GPA);
    H("USER32.dll", "CreateWindowExA", 0, h_CreateWindow, o_CreateWindow); H("USER32.dll", "ShowWindow", 0, h_ShowWindow, o_ShowWindow);
    H("USER32.dll", "SetFocus", 0, h_SetFocus, x); H("USER32.dll", "GetForegroundWindow", 0, h_GetFg, x); H("USER32.dll", "ShowCursor", 0, h_ShowCursor, x);
    H("USER32.dll", "SetCursor", 0, h_SetCursor, x); H("USER32.dll", "GetKeyState", 0, h_KeyState, x);
    }
    H("iphlpapi.dll", "GetAdaptersInfo", 0, h_Adapters, o_Adapters);
    H("d3d9.dll", "Direct3DCreate9", 0, h_D3D, o_D3D);
    H("WS2_32.dll", 0, 2, h_bind, o_bind); H("WS2_32.dll", 0, 23, h_socket, o_socket); H("WS2_32.dll", 0, 21, h_sso, o_sso);
    H("WS2_32.dll", 0, 20, h_sendto, o_sendto); H("WS2_32.dll", 0, 17, h_recvfrom, o_recvfrom); H("WS2_32.dll", 0, 4, h_connect, o_connect);
    H("WS2_32.dll", 0, 52, h_ghbn, o_ghbn); H("WS2_32.dll", "WSAGetOverlappedResult", 0, h_GOR, o_GOR); H("WS2_32.dll", "WSASendTo", 0, h_WSASendTo, o_WSASendTo); H("WS2_32.dll", "WSARecvFrom", 0, h_WSARecvFrom, o_WSARecvFrom);
    if (g_test) { CreateThread(0, 0, Watch, 0, 0, 0); CreateThread(0, 0, Peers, 0, 0, 0); }
    return TRUE;
}
