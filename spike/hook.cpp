// Test-hook voor FlatOut2.exe (GOG, v1.2): stil, zonder invoer over te nemen, met logging.
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <mmsystem.h>
#include <d3d9.h>
#include <stdio.h>
#include <stdarg.h>

static FILE* g_log; static CRITICAL_SECTION g_cs; static DWORD g_t0;
static char g_dir[MAX_PATH];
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
static void* Vt(void* obj, int i, void* repl) {
    void** v = *(void***)obj; if (v[i] == repl) return 0;
    DWORD o; VirtualProtect(v + i, 4, PAGE_READWRITE, &o); void* old = v[i]; v[i] = repl; VirtualProtect(v + i, 4, o, &o); return old;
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
static HHOOK WINAPI h_SetHook(int id, HOOKPROC, HINSTANCE, DWORD) { L("SetWindowsHookEx %d genegeerd", id); return (HHOOK)0x5118; }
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
static FARPROC WINAPI h_GPA(HMODULE m, LPCSTR n) {
    FARPROC f = o_GPA(m, n);
    // De C-runtime haalt MessageBoxA zelf op voor foutmeldingen; die zou onzichtbaar blijven wachten.
    if (f && HIWORD(n) && !strcmp(n, "MessageBoxA")) return (FARPROC)h_MsgBox;
    if (f && HIWORD(n) && !strcmp(n, "DirectInput8Create")) { *(void**)&o_DI8 = (void*)f; return (FARPROC)h_DI8; } return f;
}// ---- Direct3D: altijd venster, plus schermafdruk
static HRESULT (WINAPI* o_CreateDevice)(IDirect3D9*, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS*, IDirect3DDevice9**);
static HRESULT (WINAPI* o_Reset)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
static void Win(D3DPRESENT_PARAMETERS* p) {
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
static void Frame(IDirect3DDevice9* d) {
    static DWORD last, frames; frames++; InterlockedIncrement(&g_frames);
    if (GetTickCount() - last > 5000) { L("frames %lu", frames); frames = 0; last = GetTickCount(); Shot(d); }
    Sleep(5);
}
// Direct3D wisselt de functietabel van het apparaat na CreateDevice, dus een haak in de tabel wordt overgeslagen.
// Daarom wordt de enige Present-aanroep van het spel (0x5A6180) omgeleid; Reset wordt per frame opnieuw gehaakt.
static HRESULT WINAPI g_Present(IDirect3DDevice9* d, const RECT* a, const RECT* b, HWND w, const RGNDATA* r) {
    void* v = Vt(d, 16, h_Reset); if (v) *(void**)&o_Reset = v;
    Frame(d); return d->Present(a, b, w, r);
}
static HRESULT WINAPI h_CreateDevice(IDirect3D9* t, UINT a, D3DDEVTYPE y, HWND w, DWORD f, D3DPRESENT_PARAMETERS* p, IDirect3DDevice9** o) {
    Win(p); HRESULT r = o_CreateDevice(t, a, y, w, f, p, o); L("CreateDevice %08lX", r);
    if (SUCCEEDED(r)) { void* v; if ((v = Vt(*o, 16, h_Reset))) *(void**)&o_Reset = v; }
    return r;
}
static IDirect3D9* (WINAPI* o_D3D)(UINT);
static IDirect3D9* WINAPI h_D3D(UINT v) {
    IDirect3D9* d = o_D3D(v); L("Direct3DCreate9 %p", d);
    if (d) { void* q = Vt(d, 16, h_CreateDevice); if (q) *(void**)&o_CreateDevice = q; } return d;
}
// ---- netwerk: alleen loggen
static const char* A(const sockaddr* s, char* b) {
    if (!s) return "-"; const sockaddr_in* i = (const sockaddr_in*)s; const BYTE* p = (const BYTE*)&i->sin_addr;
    sprintf_s(b, 32, "%u.%u.%u.%u:%u", p[0], p[1], p[2], p[3], (p[0], ntohs(i->sin_port))); return b;
}
static void Dump(const char* w, SOCKET s, const char* a, const char* d, int n) {
    static LONG cnt; LONG c = InterlockedIncrement(&cnt); if (c > 400 && c % 200) return;
    char h[100] = ""; for (int i = 0; i < n && i < 32; i++) sprintf_s(h + i * 2, 4, "%02X", (BYTE)d[i]);
    L("%s s=%u %s len=%d %s", w, (unsigned)s, a, n, h);
}
static int (WINAPI* o_bind)(SOCKET, const sockaddr*, int);
static int WINAPI h_bind(SOCKET s, const sockaddr* a, int n) { char b[32]; int r = o_bind(s, a, n); int e = WSAGetLastError(); L("bind s=%u %s -> %d (%d)", (unsigned)s, A(a, b), r, r ? e : 0); WSASetLastError(e); return r; }
static SOCKET (WINAPI* o_socket)(int, int, int);
static SOCKET WINAPI h_socket(int a, int t, int p) { SOCKET s = o_socket(a, t, p); L("socket type=%d proto=%d -> %u", t, p, (unsigned)s); return s; }
static int (WINAPI* o_sso)(SOCKET, int, int, const char*, int);
static int WINAPI h_sso(SOCKET s, int l, int o, const char* v, int n) { int r = o_sso(s, l, o, v, n); L("setsockopt s=%u %x/%x=%d -> %d", (unsigned)s, l, o, n >= 4 ? *(int*)v : 0, r); return r; }
static int (WINAPI* o_sendto)(SOCKET, const char*, int, int, const sockaddr*, int);
static int WINAPI h_sendto(SOCKET s, const char* d, int n, int f, const sockaddr* a, int l) { char b[32]; int r = o_sendto(s, d, n, f, a, l); int e = WSAGetLastError(); Dump("sendto", s, A(a, b), d, n); if (r < 0) L("  fout %d", e); WSASetLastError(e); return r; }
static int (WINAPI* o_recvfrom)(SOCKET, char*, int, int, sockaddr*, int*);
static int WINAPI h_recvfrom(SOCKET s, char* d, int n, int f, sockaddr* a, int* l) { char b[32]; int r = o_recvfrom(s, d, n, f, a, l); int e = WSAGetLastError(); if (r >= 0) Dump("recvfrom", s, A(a, b), d, r); WSASetLastError(e); return r; }
static int (WINAPI* o_WSASendTo)(SOCKET, LPWSABUF, DWORD, LPDWORD, DWORD, const sockaddr*, int, LPWSAOVERLAPPED, LPWSAOVERLAPPED_COMPLETION_ROUTINE);
static int WINAPI h_WSASendTo(SOCKET s, LPWSABUF w, DWORD c, LPDWORD n, DWORD f, const sockaddr* a, int l, LPWSAOVERLAPPED o, LPWSAOVERLAPPED_COMPLETION_ROUTINE r) { char b[32]; Dump("WSASendTo", s, A(a, b), w->buf, w->len); return o_WSASendTo(s, w, c, n, f, a, l, o, r); }
static int (WINAPI* o_WSARecvFrom)(SOCKET, LPWSABUF, DWORD, LPDWORD, LPDWORD, sockaddr*, LPINT, LPWSAOVERLAPPED, LPWSAOVERLAPPED_COMPLETION_ROUTINE);
static int WINAPI h_WSARecvFrom(SOCKET s, LPWSABUF w, DWORD c, LPDWORD n, LPDWORD f, sockaddr* a, LPINT l, LPWSAOVERLAPPED o, LPWSAOVERLAPPED_COMPLETION_ROUTINE r) { static LONG k; if (InterlockedIncrement(&k) < 10) L("WSARecvFrom s=%u overlapped=%p", (unsigned)s, o); return o_WSARecvFrom(s, w, c, n, f, a, l, o, r); }
static int (WINAPI* o_connect)(SOCKET, const sockaddr*, int);
static int WINAPI h_connect(SOCKET s, const sockaddr* a, int n) { char b[32]; L("connect s=%u %s", (unsigned)s, A(a, b)); return o_connect(s, a, n); }
static hostent* (WINAPI* o_ghbn)(const char*);
static hostent* WINAPI h_ghbn(const char* n) { L("gethostbyname %s", n);
    if (n && strstr(n, "gamespy")) { WSASetLastError(WSAHOST_NOT_FOUND); return 0; } return o_ghbn(n); }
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
    DWORD c = e->ExceptionRecord->ExceptionCode;
    if (c == 0xC0000005 || c == 0xC000001D || c == 0xC0000094) L("EXCEPTIE %08lX op %p", c, e->ExceptionRecord->ExceptionAddress);
    return EXCEPTION_CONTINUE_SEARCH;
}
BOOL WINAPI DllMain(HINSTANCE, DWORD r, LPVOID) {
    if (r != DLL_PROCESS_ATTACH) return TRUE;
    InitializeCriticalSection(&g_cs); g_t0 = GetTickCount();
    GetCurrentDirectoryA(MAX_PATH, g_dir); char p[MAX_PATH]; sprintf_s(p, "%s\\spike.log", g_dir);
    g_log = _fsopen(p, "w", 0x20); L("start %s", GetCommandLineA());
    AddVectoredExceptionHandler(1, Crash);
    // FSOUND_SetOutput(-1 = automatisch) kiest altijd waveOut, dat hieronder stil is gemaakt.
    { static const BYTE c[] = {0xB8,1,0,0,0,0xEB,0x0A}; DWORD o; BYTE* a = (BYTE*)0x619E33; if (*a == 0xE8) { VirtualProtect(a, 7, PAGE_EXECUTE_READWRITE, &o); memcpy(a, c, 7); VirtualProtect(a, 7, o, &o); } else L("onbekende exe"); }
    { BYTE* a = (BYTE*)0x5A6180; static const BYTE c[] = {0x8B,0x08,0x50,0xFF,0x51,0x44}; DWORD o; if (!memcmp(a, c, 6)) { VirtualProtect(a, 6, PAGE_EXECUTE_READWRITE, &o); a[0] = 0x50; a[1] = 0xE8; *(DWORD*)(a + 2) = (DWORD)g_Present - (DWORD)(a + 6); VirtualProtect(a, 6, o, &o); } else L("Present-plek niet herkend"); }
    void* x;
    H("WINMM.dll", "waveOutGetNumDevs", 0, h_NumDevs, x); H("WINMM.dll", "waveInGetNumDevs", 0, h_NoDevs, x); H("WINMM.dll", "waveOutGetDevCapsA", 0, h_outCaps, x); H("WINMM.dll", "waveOutClose", 0, h_ok1, x); H("WINMM.dll", "waveOutReset", 0, h_outReset, x); H("WINMM.dll", "waveOutPrepareHeader", 0, h_prep, x); H("WINMM.dll", "waveOutUnprepareHeader", 0, h_unprep, x); H("WINMM.dll", "waveOutWrite", 0, h_write, x); H("WINMM.dll", "waveOutGetPosition", 0, h_pos, x);
    H("WINMM.dll", "waveOutOpen", 0, h_waveOpen, x); H("WINMM.dll", "waveInOpen", 0, h_inOpen, x);
    H("KERNEL32.dll", "LoadLibraryA", 0, h_LoadLibraryA, o_LoadLibraryA); H("ole32.dll", "CoCreateInstance", 0, h_CoCreate, o_CoCreate);
    H("USER32.dll", "SetWindowsHookExA", 0, h_SetHook, x); H("USER32.dll", "UnhookWindowsHookEx", 0, h_Unhook, x); H("USER32.dll", "MessageBoxA", 0, h_MsgBox, x);
    H("USER32.dll", "DialogBoxParamA", 0, h_Dlg, x); H("KERNEL32.dll", "GetProcAddress", 0, h_GPA, o_GPA);
    H("USER32.dll", "CreateWindowExA", 0, h_CreateWindow, o_CreateWindow); H("USER32.dll", "ShowWindow", 0, h_ShowWindow, o_ShowWindow);
    H("USER32.dll", "SetFocus", 0, h_SetFocus, x); H("USER32.dll", "GetForegroundWindow", 0, h_GetFg, x); H("USER32.dll", "ShowCursor", 0, h_ShowCursor, x);
    H("USER32.dll", "SetCursor", 0, h_SetCursor, x); H("USER32.dll", "GetKeyState", 0, h_KeyState, x); H("d3d9.dll", "Direct3DCreate9", 0, h_D3D, o_D3D);
    H("WS2_32.dll", 0, 2, h_bind, o_bind); H("WS2_32.dll", 0, 23, h_socket, o_socket); H("WS2_32.dll", 0, 21, h_sso, o_sso);
    H("WS2_32.dll", 0, 20, h_sendto, o_sendto); H("WS2_32.dll", 0, 17, h_recvfrom, o_recvfrom); H("WS2_32.dll", 0, 4, h_connect, o_connect);
    H("WS2_32.dll", 0, 52, h_ghbn, o_ghbn); H("WS2_32.dll", "WSASendTo", 0, h_WSASendTo, o_WSASendTo); H("WS2_32.dll", "WSARecvFrom", 0, h_WSARecvFrom, o_WSARecvFrom);
    CreateThread(0, 0, Watch, 0, 0, 0);
    return TRUE;
}
