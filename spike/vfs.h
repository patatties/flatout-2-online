// De spelbestanden zitten in de ene .exe (FO2_PACK). CreateFile op zo'n naam geeft een handle op die .exe; lezen en zoeken worden omgerekend.
#pragma once
#include "pack.h"
namespace vf {
static pk::Entry g_e[32]; static int g_n; static WCHAR g_exe[MAX_PATH];
struct Open { HANDLE h; pk::Entry* e; LONGLONG pos; }; static Open g_o[64]; static CRITICAL_SECTION g_lk;
static HANDLE (WINAPI* o_Create)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
static BOOL (WINAPI* o_Read)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED); static DWORD (WINAPI* o_Seek)(HANDLE, LONG, PLONG, DWORD);
static DWORD (WINAPI* o_Size)(HANDLE, LPDWORD); static BOOL (WINAPI* o_Close)(HANDLE); static BOOL (WINAPI* o_Info)(HANDLE, LPBY_HANDLE_FILE_INFORMATION);
static Open* Find(HANDLE h) { if (h && h != INVALID_HANDLE_VALUE) for (auto& o : g_o) if (o.h == h) return &o; return 0; }
static HANDLE WINAPI Create(LPCSTR n, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES q, DWORD c, DWORD f, HANDLE t) {
    const char* b = n; for (const char* p = n; p && *p; p++) if (*p == '\\' || *p == '/') b = p + 1;
    if (n && !(a & GENERIC_WRITE)) for (int i = 0; i < g_n; i++) if (!g_e[i].extract && !_stricmp(b, g_e[i].name)) {
        HANDLE h = CreateFileW(g_exe, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, 0, OPEN_EXISTING, f & ~(FILE_FLAG_NO_BUFFERING | FILE_FLAG_DELETE_ON_CLOSE), 0); L("uit de exe: %s%s -> %p", n, f & FILE_FLAG_OVERLAPPED ? " (overlapped)" : "", h); if (h == INVALID_HANDLE_VALUE) return h;
        EnterCriticalSection(&g_lk); bool ok = false; for (auto& o : g_o) if (!o.h) { o.h = h; o.e = g_e + i; o.pos = 0; ok = true; break; } LeaveCriticalSection(&g_lk);
        if (!ok) { CloseHandle(h); SetLastError(ERROR_TOO_MANY_OPEN_FILES); return INVALID_HANDLE_VALUE; } return h; }
    return o_Create(n, a, s, q, c, f, t);
}
// Het spel kijkt eerst met _stat (FindFirstFile) of een bestand bestaat.
static HANDLE (WINAPI* o_FindF)(LPCSTR, LPWIN32_FIND_DATAA);
static HANDLE WINAPI FindF(LPCSTR n, LPWIN32_FIND_DATAA d) {
    HANDLE h = o_FindF(n, d); if (h != INVALID_HANDLE_VALUE || !n) return h; DWORD e = GetLastError(); const char* b = n; for (const char* p = n; *p; p++) if (*p == 92 || *p == 47) b = p + 1;
    for (int i = 0; i < g_n; i++) if (!g_e[i].extract && !_stricmp(b, g_e[i].name)) { WIN32_FIND_DATAW w; if ((h = FindFirstFileW(g_exe, &w)) == INVALID_HANDLE_VALUE) return h;
        memset(d, 0, sizeof *d); d->dwFileAttributes = FILE_ATTRIBUTE_READONLY; d->ftCreationTime = w.ftCreationTime; d->ftLastAccessTime = w.ftLastAccessTime; d->ftLastWriteTime = w.ftLastWriteTime; d->nFileSizeHigh = (DWORD)(g_e[i].size >> 32); d->nFileSizeLow = (DWORD)g_e[i].size; strcpy_s(d->cFileName, g_e[i].name); return h; }
    SetLastError(e); return h;
}
static BOOL WINAPI Read(HANDLE h, LPVOID b, DWORD n, LPDWORD r, LPOVERLAPPED v) {
    Open* o = Find(h); if (!o) return o_Read(h, b, n, r, v);
    LONGLONG p = v ? ((LONGLONG)v->OffsetHigh << 32 | v->Offset) : o->pos, left = (LONGLONG)o->e->size - p; if (left < 0) left = 0; if (n > left) n = (DWORD)left;
    if (!n) { if (r) *r = 0; if (v) { v->Internal = 0; v->InternalHigh = 0; if (v->hEvent) SetEvent(v->hEvent); } return TRUE; }
    OVERLAPPED k = {}; OVERLAPPED* u = v ? v : &k; DWORD lo = u->Offset, hi = u->OffsetHigh; LONGLONG w = p + (LONGLONG)o->e->off; u->Offset = (DWORD)w; u->OffsetHigh = (DWORD)(w >> 32);
    DWORD g = 0; BOOL z = o_Read(h, b, n, r ? r : &g, u); DWORD e = GetLastError(); if (v) { v->Offset = lo; v->OffsetHigh = hi; } else if (z) o->pos += r ? *r : g; SetLastError(e); return z;
}
static DWORD WINAPI Seek(HANDLE h, LONG d, PLONG hi, DWORD m) {
    Open* o = Find(h); if (!o) return o_Seek(h, d, hi, m); LONGLONG x = hi ? ((LONGLONG)*hi << 32 | (DWORD)d) : d; x += m == FILE_CURRENT ? o->pos : m == FILE_END ? (LONGLONG)o->e->size : 0;
    if (x < 0) { SetLastError(ERROR_NEGATIVE_SEEK); return INVALID_SET_FILE_POINTER; } o->pos = x; if (hi) *hi = (LONG)(x >> 32); SetLastError(NO_ERROR); return (DWORD)x;
}
static DWORD WINAPI Size(HANDLE h, LPDWORD hi) { Open* o = Find(h); if (!o) return o_Size(h, hi); if (hi) *hi = (DWORD)(o->e->size >> 32); SetLastError(NO_ERROR); return (DWORD)o->e->size; }
static BOOL WINAPI Close(HANDLE h) { if (Open* o = Find(h)) { EnterCriticalSection(&g_lk); BOOL r = o_Close(h); o->h = 0; LeaveCriticalSection(&g_lk); return r; } return o_Close(h); }
static BOOL WINAPI Info(HANDLE h, LPBY_HANDLE_FILE_INFORMATION i) { BOOL r = o_Info(h, i); if (r) if (Open* o = Find(h)) { i->nFileSizeHigh = (DWORD)(o->e->size >> 32); i->nFileSizeLow = (DWORD)o->e->size; } return r; }
static void Start() {
    if (!GetEnvironmentVariableW(L"FO2_PACK", g_exe, MAX_PATH)) return; InitializeCriticalSection(&g_lk);
    HANDLE f = CreateFileW(g_exe, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, 0, OPEN_EXISTING, 0, 0); g_n = f == INVALID_HANDLE_VALUE ? 0 : pk::Table(f, g_e, 32); CloseHandle(f); L("exe met %d bestanden", g_n); if (!g_n) return;
#define V(n, h, o) *(void**)&o = Iat("KERNEL32.dll", n, 0, h)
    V("FindFirstFileA", FindF, o_FindF); V("CreateFileA", Create, o_Create); V("ReadFile", Read, o_Read); V("SetFilePointer", Seek, o_Seek); V("GetFileSize", Size, o_Size); V("CloseHandle", Close, o_Close); V("GetFileInformationByHandle", Info, o_Info);
#undef V
}
}
