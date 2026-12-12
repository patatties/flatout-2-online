// Indeling van de ene .exe: [starter, aangevuld tot HEAD] [bestanden] [tabel] [voet van 24 bytes aan het eind].
// Grote spelbestanden blijven in de .exe en worden daar rechtstreeks uit gelezen; alleen kleine programmadelen (extract=1) worden uitgepakt.
#pragma once
#include <windows.h>
namespace pk {
static const DWORD HEAD = 4 << 20; // [starter tot 2 MB][reserveplek 1][reserveplek 2]; zie update.h
static const DWORD SLOT_AT = 2 << 20, SLOT_SIZE = 1 << 20, SLOT_MAX = SLOT_SIZE - 64;
#pragma pack(push, 1)
struct Entry { char name[48]; unsigned long long off, size, hash; DWORD extract; };
struct Slot { char magic[8], ver[16]; DWORD size; unsigned long long hash; }; // nieuwere hook.dll, hoort bij de starter met dezelfde versie
struct Foot { unsigned long long table; DWORD count, zero; char magic[8]; };
#pragma pack(pop)
static bool ReadAt(HANDLE f, unsigned long long o, void* b, DWORD n) { LARGE_INTEGER l; l.QuadPart = o; DWORD r; return SetFilePointerEx(f, l, 0, FILE_BEGIN) && ReadFile(f, b, n, &r, 0) && r == n; }
static bool ReadSlot(HANDLE f, int i, Slot& s) { return ReadAt(f, SLOT_AT + i * SLOT_SIZE, &s, sizeof s) && !memcmp(s.magic, "FO2SLOT1", 8) && s.size <= SLOT_MAX && !s.ver[15]; }
static int Table(HANDLE f, Entry* e, int max) {
    LARGE_INTEGER s; Foot t; if (!GetFileSizeEx(f, &s) || s.QuadPart < (long long)sizeof t || !ReadAt(f, s.QuadPart - sizeof t, &t, sizeof t) || memcmp(t.magic, "FO2PACK1", 8) || t.count > (DWORD)max) return 0;
    return ReadAt(f, t.table, e, t.count * sizeof(Entry)) ? (int)t.count : 0;
}
}
