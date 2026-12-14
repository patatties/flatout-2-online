// Alle Lua-scripts van het spel komen langs lua_load (0x5B53B0, Lua 5.1). Hier lezen we een script in zijn geheel, passen het aan en geven het door.
#pragma once
#include <string>
namespace lu {
typedef const char* (__cdecl* Reader)(void*, void*, size_t*);
static int (__cdecl* o_load)(void*, Reader, void*, const char*);
struct Buf { std::string s; bool done; };
static const char* __cdecl Give(void*, void* d, size_t* n) { Buf* b = (Buf*)d; if (b->done) { *n = 0; return 0; } b->done = true; *n = b->s.size(); return b->s.data(); }
static bool Patch(const char* name, std::string& s);
static int __cdecl Load(void* L_, Reader r, void* d, const char* name) {
    Buf b; b.done = false; size_t n; const char* p; while ((p = r(L_, d, &n)) && n) b.s.append(p, n);
    if (GetEnvironmentVariableA("FO2_DUMPLUA", 0, 0)) { static int k; char f[MAX_PATH]; sprintf_s(f, "%s\\lua", g_dir); CreateDirectoryA(f, 0); sprintf_s(f, "%s\\lua\\%04d.lua", g_dir, k); FILE* o = _fsopen(f, "wb", 0x20); if (o) { fwrite(b.s.data(), 1, b.s.size(), o); fclose(o); } L("lua %04d %s (%u)", k++, name ? name : "-", (unsigned)b.s.size()); }
    Patch(name ? name : "", b.s); return o_load(L_, Give, &b, name);
}
static bool Swap(std::string& s, const char* a, const char* b) { size_t i = s.find(a); if (i == std::string::npos) { L("menu-aanpassing past niet: %.60s", a); return false; } s.replace(i, strlen(a), b); return true; }
// ---- "Unlock everything": de vragen "zit dit op slot?" krijgen overal nee als antwoord. De save verandert niet, dus uitzetten herstelt alles.
static bool g_unlock;
static void Ini(char* p) { sprintf_s(p, MAX_PATH, "%s\\FlatOut2Online.ini", g_dir); }
typedef int (__cdecl* Fn)(void*); static Fn o_lock[6];
template<int N> static int __cdecl Locked(void* l) { if (!g_unlock) return o_lock[N](l); ((void (__cdecl*)(void*, int))0x5B49C0)(l, 0); return 1; } // lua_pushboolean
static bool Patch(const char* name, std::string& s) {
    tf::PatchLobby(name, s); if (tf::Patch(name, s)) return true; // TwoFly: hosten/meedoen vanaf de opdrachtregel (twofly.h)
    // Het menu praat met de hook via loadstring("", "=fo2 ..."): de naam is het bericht.
    if (!strncmp(name, "=fo2 unlock=", 12)) { g_unlock = name[12] == '1'; char p[MAX_PATH]; Ini(p); WritePrivateProfileStringA("Game", "UnlockEverything", g_unlock ? "1" : "0", p); L("unlock everything: %d", g_unlock); return true; }
    if (!_stricmp(name, "@data/scripts/MultiplayerCreateGame.bed") || !_stricmp(name, "@data/scripts/MultiplayerLobby.bed") || !_stricmp(name, "@data/scripts/LobbyChangeOptions.bed")) {
        s = std::string("fo2_unlock=") + (g_unlock ? "1" : "0") + "\n" + s; // ook als het instellingenmenu nog niet geladen is (-unlock)
        // Multiplayer geeft de gewone autos al vrij, maar laat de stuntautos weg buiten de stunts. Met de optie aan staan die er ook bij.
        static const char a[] = "if path[3] ~= \"stunt\" then", b[] = "if fo2_unlock == 1 or path[3] ~= \"stunt\" then"; int n = 0;
        for (size_t i = 0; (i = s.find(a, i)) != std::string::npos; i += sizeof b - 1, n++) s.replace(i, sizeof a - 1, b);
        // De lobby gooit een stuntauto er buiten de stunts weer uit. Niet als het mag: eigen keuze met de optie aan, of de auto van de host ("same as host").
        if (!_stricmp(name, "@data/scripts/MultiplayerLobby.bed")) {
            size_t m = s.find("elseif IsStuntCar(player.Car) or Session:HasCarClassChanged() then"); if (m == std::string::npos) { L("lobby niet herkend"); return n > 0; }
            std::string t = s.substr(m); static const char w[] = "IsStuntCar(player.Car)", v[] = "fo2_stunt(player.Car,LatestSessionInfo.CarClass)"; size_t i = 0;
            for (int k = 0; k < 3 && (i = t.find(w, i)) != std::string::npos; k++, i += sizeof v - 1) t.replace(i, sizeof w - 1, v);
            if (Swap(t, "if IsStuntCar(LatestSessionInfo.CarClass - 5) then", "if false then"))
                s = "function fo2_stunt(car,class) return IsStuntCar(car) and not ((class == SessionInfo.CarClass.Any and fo2_unlock == 1) or class == car + 5) end " + s.substr(0, m) + t;
        }
        L("%s: %d autolijsten aangepast", name, n); return n > 0;
    }
    if (g_test && !strncmp(name, "=fo2 log ", 9)) { L("lua: %s", name + 9); return true; }
    if (g_test && !_stricmp(name, "@data/scripts/CarSelectionGenericMenu.bed")) // test: hele autolijst met slot in het log
        return Swap(s, "\tmenu_carselection.back=backaction\r\n", "\tmenu_carselection.back=backaction\r\n\tfor k,v in ipairs(menu_carselection.carlist) do loadstring(\"\",\"=fo2 log auto \"..k..\" id \"..v.index..\" slot \"..tostring(Garage:IsCarLocked(v.index))..\" unlock \"..tostring(fo2_unlock)..\" \"..db.FlatOut2.Cars:GetProperty(\"Car\",v.index):GetFullPath()) end\r\n");
    if (_stricmp(name, "@data/scripts/OptionsMenu.bed")) return false;
    std::string t = s; // alles of niets
    size_t a = t.find("local options_game_pc"); if (a == std::string::npos) { L("instellingenmenu niet herkend"); return false; }
    std::string head = t.substr(0, a), rest = t.substr(a);
    if (!Swap(rest, "\t[7] = {},", "\t[7] = { title=L\"UNLOCK EVERYTHING\", type=TYPE_VALUE, category=\"\", setting=\"\", data = { TRANSLATOR(OPTIONS_OFF), TRANSLATOR(OPTIONS_ON) }, get=function() return fo2_unlock end, action=function(old,new) fo2_unlock=new; loadstring(\"\",\"=fo2 unlock=\"..new) end },\r\n\t[8] = {},")) return false;
    if (!Swap(rest, "\t[8] = { title=TRANSLATOR(OPTIONS_RESET)", "\t[9] = { title=TRANSLATOR(OPTIONS_RESET)")) return false;
    size_t v = rest.find("local function create_value"); if (v == std::string::npos) return false; std::string val = rest.substr(v); rest.resize(v);
    size_t g = val.find("o.getValue = function(self)"); if (g == std::string::npos) return false; g = val.find('\n', g); val.insert(g + 1, "\t\tif self.item.get then return self.item.get() end\r\n");
    s = head + "fo2_unlock=" + (g_unlock ? "1" : "0") + "\r\n" + rest + val; L("optie Unlock everything toegevoegd"); return true;
}
template<int N> static void Wrap(DWORD slot, DWORD fn) { void** v = (void**)slot; if ((DWORD)*v != fn) { L("slotfunctie %08lX niet herkend", fn); return; } DWORD o; VirtualProtect(v, 4, PAGE_READWRITE, &o); *(void**)&o_lock[N] = *v; *v = (void*)Locked<N>; VirtualProtect(v, 4, o, &o); }
static void StartUnlock() {
    char p[MAX_PATH]; Ini(p); g_unlock = GetPrivateProfileIntA("Game", "UnlockEverything", 0, p) != 0;
    if (tf::g_unlock >= 0) { g_unlock = tf::g_unlock == 1; L("unlock everything: %d (opdrachtregel of FO2_UNLOCK, alleen deze keer)", g_unlock); }
    Wrap<0>(0x696F50, 0x4660A0); Wrap<1>(0x697258, 0x4747B0); Wrap<2>(0x697270, 0x4748F0); Wrap<3>(0x6972DC, 0x474F20); Wrap<4>(0x6972AC, 0x474C50); Wrap<5>(0x697288, 0x474A50);
}
static void Start() { // verplaats de eerste 6 bytes (push ebp; mov ebp,esp; sub esp,18h)
    BYTE* a = (BYTE*)0x5B53B0; static const BYTE c[] = {0x55,0x8B,0xEC,0x83,0xEC,0x18}; if (memcmp(a, c, 6)) { L("lua_load niet herkend"); return; }
    BYTE* t = (BYTE*)VirtualAlloc(0, 32, MEM_COMMIT, PAGE_EXECUTE_READWRITE); memcpy(t, a, 6); t[6] = 0xE9; *(DWORD*)(t + 7) = (DWORD)(a + 6) - (DWORD)(t + 11); *(void**)&o_load = t;
    DWORD o; VirtualProtect(a, 6, PAGE_EXECUTE_READWRITE, &o); a[0] = 0xE9; *(DWORD*)(a + 1) = (DWORD)Load - (DWORD)(a + 5); a[5] = 0x90; VirtualProtect(a, 6, o, &o);
}
}
