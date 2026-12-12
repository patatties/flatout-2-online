// Test: "trace" in cmd.txt schrijft alle Direct3D-aanroepen van een beeldje naar trace.txt (nummer in de functietabel, aanroeper, argumenten).
#pragma once
namespace tr {
static void** g_old; static FILE* g_f; static int g_on; static void *g_tab[119], *g_sav[119];
static void Set(void** t, void** v) { DWORD o; VirtualProtect(t, sizeof g_tab, PAGE_READWRITE, &o); memcpy(t, v, sizeof g_tab); VirtualProtect(t, sizeof g_tab, o, &o); }
static void __cdecl Log(int i, DWORD* s) { // s[0] = aanroeper, s[1] = apparaat, dan de argumenten
    if (!g_f) return; fprintf(g_f, "%d %08lX", i, s[0]); for (int k = 2; k < 8; k++) fprintf(g_f, " %lX", s[k]);
    if (i == 94 && s[4] <= 8) { float* v = (float*)s[3]; fputs(" |", g_f); for (DWORD k = 0; k < s[4] * 4; k++) fprintf(g_f, " %g", v[k]); }
    if (i == 47) { DWORD* v = (DWORD*)s[2]; fprintf(g_f, " | %lu %lu %lu %lu", v[0], v[1], v[2], v[3]); } if (i == 75 && s[2]) { LONG* v = (LONG*)s[2]; fprintf(g_f, " | %ld %ld %ld %ld", v[0], v[1], v[2], v[3]); }
    if (i == 44) { float* v = (float*)s[3]; fputs(" |", g_f); for (int k = 0; k < 16; k++) fprintf(g_f, " %g", v[k]); } fputc('\n', g_f);
}
static void __cdecl Quad(DWORD* s) { // 2D-vlak: plek en wie het tekent
    if (!g_f || g_on != 2) return; float* v = (float*)s[1]; fprintf(g_f, "Q %g %g |", v[0], v[1]); int n = 0; for (int k = 0; k < 400 && n < 14; k++) if (s[k] > 0x401005 && s[k] < 0x651000 && (*(BYTE*)(s[k] - 5) == 0xE8 || *(BYTE*)(s[k] - 2) == 0xFF || *(BYTE*)(s[k] - 3) == 0xFF || *(BYTE*)(s[k] - 6) == 0xFF)) { fprintf(g_f, " %lX", s[k]); n++; } fputc('\n', g_f);
}
static __declspec(naked) void h_Q1() { __asm { pushad
    lea eax, [esp + 32]
    push eax
    call Quad
    add esp, 4
    popad
    push eax
    mov eax, 0x8DA44C
    cmp dword ptr [eax], 0x100
    pop eax
    push 0x5AB4CA
    ret } }
static __declspec(naked) void h_Q2() { __asm { pushad
    lea eax, [esp + 32]
    push eax
    call Quad
    add esp, 4
    popad
    push eax
    mov eax, 0x8DA44C
    cmp dword ptr [eax], 0x100
    pop eax
    push 0x5AB51A
    ret } }
static void Frame(IDirect3DDevice9* d) {
    if (g_on == 1) { static bool q; if (!q) { q = true; Jmp((BYTE*)0x5AB4C0, h_Q1); Jmp((BYTE*)0x5AB510, h_Q2); } void** t = *(void***)d; g_old = t; BYTE* c = (BYTE*)VirtualAlloc(0, 119 * 32, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        for (int i = 0; i < 119; i++, c += 32) { // pushad; lea eax,[esp+32]; push eax; push i; call Log; add esp,8; popad; jmp oud
            BYTE q[] = {0x60,0x8D,0x44,0x24,0x20,0x50,0x6A,(BYTE)i,0xE8,0,0,0,0,0x83,0xC4,0x08,0x61,0xE9,0,0,0,0}; memcpy(c, q, sizeof q); *(DWORD*)(c + 9) = (DWORD)Log - (DWORD)(c + 13); *(DWORD*)(c + 18) = (DWORD)t[i] - (DWORD)(c + 22); g_tab[i] = i < 3 || i == 17 ? t[i] : c; }
        char p[MAX_PATH]; sprintf_s(p, "%s\\trace.txt", g_dir); g_f = _fsopen(p, "wt", 0x20); memcpy(g_sav, t, sizeof g_sav); Set(t, g_tab); g_on = 2; }
    else if (g_on == 2) { Set(g_old, g_sav); if (g_f) fclose(g_f); g_f = 0; g_on = 0; L("trace klaar"); }
}
}
