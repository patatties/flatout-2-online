// Resolutie: het spel start standaard op 1280x1024 en heeft geen keuze in zijn menu. Wij nemen die van het bureaublad, of [Display] Width/Height in de ini.
// FO2_RES=3440x1440 (tests) voegt een schermstand toe die dit scherm niet heeft; in een venster buiten beeld kan dat gewoon.
#pragma once
#include <math.h>
static void Jmp(BYTE* a, void* to);
namespace wd {
static int g_w, g_h; static bool g_fake;
static void Pick() {
    char p[MAX_PATH], e[32]; sprintf_s(p, "%s\\FlatOut2Online.ini", g_dir); g_w = GetPrivateProfileIntA("Display", "Width", 0, p); g_h = GetPrivateProfileIntA("Display", "Height", 0, p);
    if (g_test) { if (GetEnvironmentVariableA("FO2_RES", e, 32) && sscanf_s(e, "%dx%d", &g_w, &g_h) == 2) g_fake = true; else g_w = g_h = 0; return; }
    if (g_w < 640 || g_h < 480) { DEVMODEA m = {}; m.dmSize = sizeof m; if (EnumDisplaySettingsA(0, ENUM_CURRENT_SETTINGS, &m)) { g_w = m.dmPelsWidth; g_h = m.dmPelsHeight; } else g_w = g_h = 0; }
}
static void __cdecl Set() { if (g_w) { *(int*)0x6D68E8 = g_w; *(int*)0x6D68EC = g_h; *(int*)0x6D68F0 = 32; } }
static __declspec(naked) void BeforeModes() { __asm { pushad
    call Set
    popad
    mov eax, [ebx + 4]
    cmp eax, ebx
    push 0x450DD9
    ret } } // device.cfg is gelezen (of er is er geen), de schermstanden worden hierna opgezocht
static UINT (WINAPI* o_Count)(IDirect3D9*, UINT, D3DFORMAT); static HRESULT (WINAPI* o_Enum)(IDirect3D9*, UINT, D3DFORMAT, UINT, D3DDISPLAYMODE*);
static UINT WINAPI Count(IDirect3D9* d, UINT a, D3DFORMAT f) { UINT n = o_Count(d, a, f); return n ? n + 1 : 0; }
static HRESULT WINAPI Enum(IDirect3D9* d, UINT a, D3DFORMAT f, UINT i, D3DDISPLAYMODE* m) { UINT n = o_Count(d, a, f); if (i != n) return o_Enum(d, a, f, i, m); m->Width = g_w; m->Height = g_h; m->RefreshRate = 60; m->Format = f; return D3D_OK; }
static void Start() {
    Pick(); if (!g_w) return; L("resolutie %dx%d", g_w, g_h); static const BYTE c[] = {0x8B,0x43,0x04,0x3B,0xC3}; if (memcmp((void*)0x450DD4, c, sizeof c)) { L("schermkeuze niet herkend"); return; }
    Jmp((BYTE*)0x450DD4, BeforeModes); DWORD o, *w = (DWORD*)0x450B3B, *h = (DWORD*)0x450B45; if (*w == 1280 && *h == 1024) { VirtualProtect(w, 16, PAGE_EXECUTE_READWRITE, &o); *w = g_w; *h = g_h; VirtualProtect(w, 16, o, &o); } // ook zonder device.cfg
}
static void D3D(IDirect3D9* d) { if (!g_fake) return; void* q; if ((q = Vt(d, 6, Count))) *(void**)&o_Count = q; if ((q = Vt(d, 7, Enum))) *(void**)&o_Enum = q; }
// ---- Beeldverhouding. Het spel kent alleen 4:3 en rekt alles uit tot de schermbreedte.
// 3D (camera, 0x551970): de hoogte blijft, het zicht wordt breder. 2D (alles gaat door de verzamelfunctie 0x5AB5D0, in schermpunten): terug naar 4:3 in het midden.
// In de race blijven vlakken over de volle breedte (donker maken, flitsen) breed. Buiten de race (menu's, laden, filmpjes) komen er zwarte balken naast. Uitzetten: [Display] Stretch=1.
static float g_k = 1; static bool g_stretch, g_3d, g_race; // g_k: hoeveel breder dan 4:3
static void __cdecl Frustum(float* f, float fov, float asp, float n, float z) {
    float t = tanf(fov * .5f) * n, w = t; if (asp > .749f && asp < .751f) { w = t * g_k; g_3d = true; }
    f[0] = -w; f[1] = w; f[2] = -t * asp; f[3] = t * asp; f[4] = n; f[5] = z; f[6] = 0;
}
static __declspec(naked) void h_Frustum() { __asm {
    push eax
    push [esp + 20]
    push [esp + 20]
    push [esp + 20]
    push [esp + 20]
    push eax
    call Frustum
    add esp, 20
    pop eax
    ret 16 } }
// De camera's in het spel rekenen hun beeldhoek zelf uit op twee plekken; daar alleen links en rechts verbreden.
static __declspec(naked) void h_Cam1() { __asm {
    fstp dword ptr [eax + 0x100]
    fld dword ptr [eax + 0xF0]
    fmul g_k
    fstp dword ptr [eax + 0xF0]
    fld dword ptr [eax + 0xF4]
    fmul g_k
    fstp dword ptr [eax + 0xF4]
    mov g_3d, 1
    push 0x4C9F69
    ret } }
static __declspec(naked) void h_Cam2() { __asm {
    fld dword ptr [esi]
    fmul g_k
    fstp dword ptr [esi]
    fld dword ptr [esi + 4]
    fmul g_k
    fstp dword ptr [esi + 4]
    mov g_3d, 1
    push 0x5920B0
    ret } }
// Dingen die bij een plek in de wereld horen (naampjes boven auto's, zon en schittering) moeten na het smaller maken nog op die plek staan. Ze krijgen vooraf de omgekeerde verschuiving, plus 100000 als merkteken voor Quads.
static const float MARK = 100000; static float Shift(float x) { if (g_k <= 1.001f) return 0; float c = *(int*)(*(BYTE**)0x8DA718 + 8) * .5f; return (x - c) * (g_k - 1) + MARK; }
static void __cdecl Own4(float* v) { float s = Shift((v[0] + v[6] + v[12] + v[18]) * .25f); for (int i = 0; i < 24; i += 6) v[i] += s; }
static void __cdecl Own2(float* v) { float s = Shift((v[0] + v[2]) * .5f); v[0] += s; v[2] += s; }
static void __cdecl OwnText(float* x, float w) { *x += Shift(*x + w * .5f); }
static __declspec(naked) void h_Flare() { __asm { pushad
    push [esp + 32]
    call Own4
    add esp, 4
    popad
    call dword ptr [edx + 0xD4]
    push 0x59702E
    ret } }
static __declspec(naked) void h_Sun() { __asm { pushad
    push [esp + 32]
    call Own2
    add esp, 4
    popad
    call dword ptr [edx + 0xD8]
    push 0x596966
    ret } }
static __declspec(naked) void h_Name() { __asm { pushad // aanroep op 0x473D8A: [esp] = terug, dan x; de tekstbreedte staat op [esp+0x38]
    lea eax, [esp + 36]
    push [esp + 32 + 0x38]
    push eax
    call OwnText
    add esp, 8
    popad
    push 0x54F050
    ret } }
static void __cdecl Quads(BYTE* r) { // 4 punten per vlak, 6 getallen per punt (x eerst)
    int n = *(int*)0x8DA44C; float w = (float)*(int*)(r + 8), s = 1 / g_k, c = w * .5f, *v = *(float**)(r + 0x1A8); if (g_k <= 1.001f || !v) return;
    for (; n-- > 0; v += 24) {
        float a = v[0], b = v[0]; for (int i = 6; i < 24; i += 6) { if (v[i] < a) a = v[i]; if (v[i] > b) b = v[i]; }
        if (a > MARK * .5f) { for (int i = 0; i < 24; i += 6) v[i] = c + (v[i] - MARK - c) * s; continue; }
        if (g_race && a <= 1 && b >= w - 1) continue; if (g_race && (b <= 0 || a >= w)) { for (int i = 0; i < 24; i += 6) v[i] = -9; continue; } // wachtte buiten het 4:3-beeld
        for (int i = 0; i < 24; i += 6) v[i] = c + (v[i] - c) * s; }
}
static __declspec(naked) void h_Flush() { __asm {
    pushad
    push esi
    call Quads
    add esp, 4
    popad
    push ecx
    mov ecx, 0x8DA44C
    mov eax, [ecx]
    pop ecx
    push 0x5AB5D5
    ret } }
static void __cdecl MapQuad(BYTE* r, BYTE* s) { // het baankaartje tekent zichzelf: 4 punten van 28 bytes
    float w = (float)*(int*)(r + 8) * .5f; BYTE* v = *(BYTE**)(s + 0x2C); if (g_k > 1.001f) for (int i = 0; i < 4; i++) { float& x = *(float*)(v + i * 28); x = w + (x - w) / g_k; }
}
static __declspec(naked) void h_Map() { __asm {
    mov eax, [esp]
    pushad
    push eax
    push edi
    call MapQuad
    add esp, 8
    popad
    mov ecx, edi
    call dword ptr [ebp + 0xC8]
    push 0x4C711F
    ret } }
// Fout in het spel zelf: is het eerste woord van een melding al te breed, dan overschrijft de regelafbreking de eerste letter ("OK#START RACE" op 1440 hoog).
static __declspec(naked) void h_Wrap() { __asm {
    mov eax, [ebp - 0x0C]
    test eax, eax
    jz first
    lea ecx, [eax + 1]
    push 0x4965BE
    ret
first:
    push 0x4965E5
    ret } }
static void Call(BYTE* a, void* to) { Jmp(a, to); DWORD o; VirtualProtect(a, 1, PAGE_EXECUTE_READWRITE, &o); *a = 0xE8; VirtualProtect(a, 1, o, &o); }
static void StartWide() {
    static const BYTE q[] = {0x8B,0x45,0xF4,0x8D,0x48,0x01}; if (!memcmp((void*)0x4965B8, q, sizeof q)) Jmp((BYTE*)0x4965B8, h_Wrap);
    static const BYTE a[] = {0xD9,0x44,0x24,0x04,0x8B,0x4C,0x24,0x0C}, b[] = {0xA1,0x4C,0xA4,0x8D,0x00}; char p[MAX_PATH]; sprintf_s(p, "%s\\FlatOut2Online.ini", g_dir);
    g_stretch = GetPrivateProfileIntA("Display", "Stretch", 0, p) != 0; if (g_stretch) return; if (memcmp((void*)0x551970, a, sizeof a) || memcmp((void*)0x5AB5D0, b, sizeof b)) { L("beeldopbouw niet herkend"); g_stretch = true; return; }
    Jmp((BYTE*)0x551970, h_Frustum); Jmp((BYTE*)0x5AB5D0, h_Flush);
    static const BYTE c1[] = {0xD9,0x98,0x00,0x01,0x00,0x00}, c2[] = {0xE8,0xAE,0x62,0x0C,0x00}; if (memcmp((void*)0x4C9F63, c1, sizeof c1) || memcmp((void*)0x4CBDFD, c2, sizeof c2)) { L("camera niet herkend"); return; }
    static const BYTE f1[] = {0xFF,0x92,0xD4,0,0,0}, f2[] = {0xFF,0x92,0xD8,0,0,0}, f3[] = {0xE8,0xC1,0xB2,0x0D,0x00}; if (!memcmp((void*)0x597028, f1, 6) && !memcmp((void*)0x596960, f2, 6) && !memcmp((void*)0x473D8A, f3, 5)) { Jmp((BYTE*)0x597028, h_Flare); Jmp((BYTE*)0x596960, h_Sun); Call((BYTE*)0x473D8A, h_Name); } else L("naampjes niet herkend");
    static const BYTE m[] = {0xFF,0x95,0xC8,0x00,0x00,0x00}; if (!memcmp((void*)0x4C7119, m, sizeof m)) Jmp((BYTE*)0x4C7119, h_Map);
    Jmp((BYTE*)0x4C9F63, h_Cam1); Call((BYTE*)0x4CBDFD, h_Cam2);
}
static void Present(IDirect3DDevice9* d) { // zwarte balken tekenen en bepalen of het volgende beeldje een race is
    IDirect3DSurface9* bb = 0; if (g_stretch || FAILED(d->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb))) return; D3DSURFACE_DESC q; bb->GetDesc(&q); float k = q.Width * .75f / q.Height; bool race = g_3d && *(void**)0x8E8424;
    if (g_k > 1.001f && !race) { LONG z = (LONG)(q.Width * (1 - 1 / g_k) * .5f + .5f); RECT l = {0, 0, z, (LONG)q.Height}, r = {(LONG)q.Width - z, 0, (LONG)q.Width, (LONG)q.Height}; d->ColorFill(bb, &l, 0xFF000000); d->ColorFill(bb, &r, 0xFF000000); }
    g_k = k > 1 ? k : 1; g_race = race; g_3d = false; bb->Release();
}
}
