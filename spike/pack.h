// Indeling van de ene .exe: [starter, aangevuld tot HEAD] [bestanden] [tabel] [voet van 24 bytes aan het eind].
// Grote spelbestanden blijven in de .exe en worden daar rechtstreeks uit gelezen; alleen kleine programmadelen (extract=1) worden uitgepakt.
#pragma once
#include <windows.h>
namespace pk {
static const DWORD HEAD = 4 << 20; // ruimte voor een grotere starter bij een update
#pragma pack(push, 1)
struct Entry { char name[48]; unsigned long long off, size, hash; DWORD extract; };
struct Foot { unsigned long long table; DWORD count, zero; char magic[8]; };
#pragma pack(pop)
static bool ReadAt(HANDLE f, unsigned long long o, void* b, DWORD n) { LARGE_INTEGER l; l.QuadPart = o; DWORD r; return SetFilePointerEx(f, l, 0, FILE_BEGIN) && ReadFile(f, b, n, &r, 0) && r == n; }
static int Table(HANDLE f, Entry* e, int max) {
    LARGE_INTEGER s; Foot t; if (!GetFileSizeEx(f, &s) || s.QuadPart < (long long)sizeof t || !ReadAt(f, s.QuadPart - sizeof t, &t, sizeof t) || memcmp(t.magic, "FO2PACK1", 8) || t.count > (DWORD)max) return 0;
    return ReadAt(f, t.table, e, t.count * sizeof(Entry)) ? (int)t.count : 0;
}
}
