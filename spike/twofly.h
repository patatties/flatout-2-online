// Opdrachtregel voor TwoFly: meteen hosten of meedoen, zonder door de menu's te klikken. Zie README.md voor de opties.
// Werkwijze: de hook haalt onze opties uit de opdrachtregel (het spel zelf ziet ze niet, want zijn eigen -host/-join/-password gedragen
// zich anders) en zet in de menuscripts de vlaggen die de originele "dedicated"-route van het spel gebruikt: profiel laden, LAN-menu,
// spel maken met CreateSessionFromCommandLine en dan de wachtkamer. Meedoen gaat via de gewone zoeklijst, die alleen het doel vindt.
#pragma once
#include <string>
#include <vector>
namespace tf {
static int g_host;                  // 0 niet, 1 lan, 2 steam
static int g_who = -1;              // Steam-lobbytype: 2 openbaar, 1 vrienden, 0 alleen uitnodiging; -1 = niet opgegeven
static std::string g_name, g_track, g_mode, g_cars; static int g_laps, g_max;
static bool g_pw; static unsigned long long g_pwHash; // het wachtwoord zelf wordt niet bewaard en nooit gelogd
static int g_join;                  // 0 niet, 1 lan, 2 steam
static DWORD g_joinIp;              // lan: doeladres (host-volgorde)
static unsigned long long g_joinId; // steam: lobby-id of SteamID van de host
static int g_unlock = -1;           // -unlock / FO2_UNLOCK: 1 aan, 0 uit, -1 = instelling uit FlatOut2Online.ini
static char* g_cmd;                 // opdrachtregel zonder onze opties, voor het spel
// Lobbygegevens die het lobbyscript meldt (alleen bij de host), gelezen door de Steam-laag.
static CRITICAL_SECTION g_mk; static volatile LONG g_metaVer; static std::string g_meta[7]; // map, mode, cars, laps, players, max, profielnaam

static unsigned long long Fnv(const char* s) { unsigned long long h = 14695981039346656037ull; for (const char* p = "fo2pw:"; *p; p++) h = (h ^ (BYTE)*p) * 1099511628211ull; for (; *s; s++) h = (h ^ (BYTE)*s) * 1099511628211ull; return h; }
static std::vector<std::string> Split(const char* c) { // zoals CommandLineToArgv: aanhalingstekens groeperen
    std::vector<std::string> v; const char* p = c;
    for (;;) { while (*p == ' ' || *p == '\t') p++; if (!*p) break; std::string t; bool q = false;
        for (; *p && (q || (*p != ' ' && *p != '\t')); p++) { if (*p == '"') q = !q; else t += *p; } v.push_back(t); }
    return v;
}
static std::string Quote(const std::string& s) { return s.empty() || s.find_first_of(" \t") != std::string::npos ? "\"" + s + "\"" : s; }
static std::string Low(std::string s) { for (auto& c : s) c = (char)tolower((BYTE)c); return s; }
static bool Ip(const char* s, DWORD& ip) { unsigned a, b, c, d; char e; if (sscanf_s(s, "%u.%u.%u.%u%c", &a, &b, &c, &d, &e, 1) < 4 || a > 255 || b > 255 || c > 255 || d > 255) return false; ip = a << 24 | b << 16 | c << 8 | d; return true; }
static void Parse() {
    const char* c = GetCommandLineA(); std::vector<std::string> a = Split(c); std::string out;
    // Het eerste woord (de exe) blijft letterlijk staan.
    { const char* p = c; while (*p == ' ') p++; const char* s = p; bool q = false; for (; *p && (q || *p != ' '); p++) if (*p == '"') q = !q; out.assign(s, p); }
    char env[8]; if (GetEnvironmentVariableA("FO2_UNLOCK", env, 8)) g_unlock = atoi(env) ? 1 : 0;
    for (size_t i = 1; i < a.size(); i++) {
        std::string k = Low(a[i]), v = i + 1 < a.size() ? a[i + 1] : ""; bool used = true;
        if (k == "-host") { std::string w = Low(v); g_host = w == "lan" ? 1 : w == "steam" ? 2 : 0; if (!g_host) L("twofly: -host '%s' onbekend (lan of steam)", v.c_str()); }
        else if (k == "-who") { std::string w = Low(v); g_who = w == "all" || w == "public" ? 2 : w == "friends" ? 1 : w == "private" || w == "invite" ? 0 : -1; if (g_who < 0) L("twofly: -who '%s' onbekend (all, friends of private)", v.c_str()); }
        else if (k == "-name") g_name = v;
        else if (k == "-password") { g_pw = !v.empty(); g_pwHash = Fnv(v.c_str()); }
        else if (k == "-track") g_track = v;
        else if (k == "-mode") g_mode = Low(v);
        else if (k == "-cars") g_cars = Low(v);
        else if (k == "-laps") g_laps = atoi(v.c_str());
        else if (k == "-max") g_max = atoi(v.c_str());
        else if (k == "-unlock") g_unlock = atoi(v.c_str()) ? 1 : 0;
        else if (k == "-join") { std::string w = Low(v);
            if (!w.compare(0, 6, "steam:")) { g_joinId = _strtoui64(w.c_str() + 6, 0, 10); g_join = g_joinId ? 2 : 0; }
            else { std::string h = !w.compare(0, 4, "lan:") ? w.substr(4) : w; size_t d = h.find(':'); if (d != std::string::npos) h.resize(d); g_join = Ip(h.c_str(), g_joinIp) ? 1 : 0; }
            if (!g_join) L("twofly: -join '%s' onbekend (lan:<ip>[:poort] of steam:<lobby-id>)", v.c_str()); }
        else used = false;
        if (used) { if (i + 1 < a.size()) i++; continue; }
        out += " " + Quote(a[i]);
    }
    if (g_host && g_join) { L("twofly: -host en -join samen; alleen -host telt"); g_join = 0; }
    for (auto* s : {&g_name}) { std::string t; for (char ch : *s) if ((BYTE)ch >= 32 && ch != '"' && ch != '\\') t += ch; if (t.size() > 60) t.resize(60); *s = t; }
    if (g_max) g_max = g_max < 2 ? 2 : g_max > 8 ? 8 : g_max;
    g_cmd = _strdup(out.c_str()); InitializeCriticalSection(&g_mk);
    L("twofly: host=%d who=%d naam='%s' baan='%s' modus='%s' autos='%s' ronden=%d max=%d wachtwoord=%s join=%d unlock=%d", g_host, g_who, g_name.c_str(), g_track.c_str(), g_mode.c_str(), g_cars.c_str(), g_laps, g_max, g_pw ? "ja" : "nee", g_join, g_unlock);
}
static LPSTR WINAPI h_GetCommandLineA() { return g_cmd; }

// ---- menuscripts
static std::string LuaStr(const std::string& s) { std::string o = "\""; for (char c : s) { if (c == '"' || c == '\\') o += '\\'; o += c; } return o + "\""; }
static bool Ins(std::string& s, const char* at, const char* add, bool before = true) { size_t i = s.find(at); if (i == std::string::npos) { L("twofly: menuscript niet herkend: %.50s", at); return false; } s.insert(before ? i : i + strlen(at), add); return true; }
// Kiest baan, modus, autoklasse, ronden en spelers in de sessie die CreateSessionFromCommandLine net maakte. Ongeldige waarden worden
// standaardwaarden (met een regel in het logboek), nooit een fout.
static const char APPLY[] =
"function fo2_apply(info)\n"
" local h=fo2_host or {}\n"
" local function norm(s) return string.lower(string.gsub(s or '','[^%w]','')) end\n"
" local mode=h.mode\n"
" if mode and mode~='race' and mode~='derby' and mode~='stunt' then fo2msg('twofly: -mode '..mode..' onbekend, race') mode=nil end\n"
" local tr\n"
" if h.track then local n=tonumber(h.track) if n and Levels[n] and Levels[n].TrackType then tr=n else for i=1,200 do local l=Levels[i] if l and l.TrackType and l.Name and norm(l.Name)==norm(h.track) then tr=i break end end end\n"
"  if not tr then fo2msg('twofly: baan '..h.track..' onbekend') end end\n"
" if tr and not mode then local t=Levels[tr].TrackType mode=(t==TRACKTYPE_DERBY and 'derby') or (t==TRACKTYPE_STUNT and 'stunt') or 'race' end\n"
" mode=mode or 'race'\n"
" local ok={race={TRACKTYPE_FOREST,TRACKTYPE_FIELDS,TRACKTYPE_CANAL,TRACKTYPE_CITY,TRACKTYPE_DESERT,TRACKTYPE_RACING,TRACKTYPE_EVENT},derby={TRACKTYPE_DERBY,TRACKTYPE_EVENT},stunt={TRACKTYPE_STUNT}}\n"
" local function valid(i) local l=Levels[i] if not l then return false end for _,t in ipairs(ok[mode]) do if l.TrackType==t then return true end end return false end\n"
" if tr and not valid(tr) then fo2msg('twofly: baan past niet bij modus '..mode) tr=nil end\n"
" if not tr then for i=1,200 do if valid(i) then tr=i break end end end\n"
" local rules=(mode=='derby' and ReplicatedSession.GAMETYPE_DERBY_WRECKING) or (mode=='stunt' and ReplicatedSession.GAMETYPE_STUNT) or ReplicatedSession.GAMETYPE_RACE\n"
" local laps=tonumber(h.laps)\n"
" if mode=='race' then laps=laps or Levels[tr].Laps or 4 if laps<1 then laps=1 elseif laps>10 then laps=10 end\n"
" elseif mode=='derby' then local best=6 for _,m in ipairs({6,9,12,15}) do if laps and math.abs(m-laps)<math.abs(best-laps) then best=m end end laps=best\n"
" else laps=-1000 end\n"
" info.Races[1].StageNr=tr info.Races[1].TrackType=rules info.Races[1].EventType=rules info.Races[1].LapsOrTimeLimit=laps\n"
" local c=SessionInfo.CarClass local cars={any=c.Any,derby=c.ClassA,race=c.ClassB,racing=c.ClassB,street=c.ClassC}\n"
" if h.cars and not cars[h.cars] then fo2msg('twofly: -cars '..h.cars..' onbekend, any') end\n"
" info.CarClass=(mode~='stunt' and cars[h.cars or 'any']) or c.Any\n"
" if h.max then info.MaxPublicSlots=h.max end\n"
" if h.name then info.SessionName=L(h.name) end\n"
" fo2msg('twofly: spel gemaakt: baan '..tr..' '..tostring(Levels[tr].Name)..', modus '..mode..', ronden/minuten '..laps..', spelers '..info.MaxPublicSlots)\n"
"end\n";
// Meldt de gegevens voor de Steam-lobby (alleen de host, alleen bij een wijziging).
static const char REPORT[] =
"function fo2_report(info)\n"
" if not Session:IsHost() then return end\n"
" local r=info.Races[info.NextRace] if not r then return end\n"
" local l=Levels[r.StageNr]\n"
" local m=(r.EventType==ReplicatedSession.GAMETYPE_STUNT and 'Stunt') or ((r.EventType==ReplicatedSession.GAMETYPE_DERBY_WRECKING or r.EventType==ReplicatedSession.GAMETYPE_DERBY_LMS) and 'Derby') or 'Race'\n"
" local c=SessionInfo.CarClass local k=info.CarClass\n"
" local cars=(k==c.Any and 'Any') or (k==c.ClassA and 'Derby') or (k==c.ClassB and 'Race') or (k==c.ClassC and 'Street') or (k==c.Stunt and 'Stunt') or (k>=5 and 'Same as host') or ''\n"
" local laps='' if m=='Race' then laps=tostring(r.LapsOrTimeLimit) end\n"
" local n=PlayerProfile:GetName() if type(n)~='string' then n='' end\n"
" local s='=fo2 info\\1'..(l and l.Name or '')..'\\1'..m..'\\1'..cars..'\\1'..laps..'\\1'..Session:GetNumPlayers()..'\\1'..(info.MaxPublicSlots+info.MaxPrivateSlots)..'\\1'..n\n"
" if s~=fo2_last then fo2_last=s loadstring('',s) end\n"
"end\n";
static void Meta(const char* m) { // "info\1map\1mode\1cars\1laps\1players\1max\1naam"
    std::string s = m; size_t p = 0; EnterCriticalSection(&g_mk);
    for (int i = 0; i < 7; i++) { size_t e = s.find('\1', p); g_meta[i] = s.substr(p, e == std::string::npos ? std::string::npos : e - p); if (e == std::string::npos) { for (int j = i + 1; j < 7; j++) g_meta[j].clear(); break; } p = e + 1; }
    LeaveCriticalSection(&g_mk); InterlockedIncrement(&g_metaVer);
    L("twofly: lobbygegevens baan=%s modus=%s autos=%s ronden=%s spelers=%s/%s", g_meta[0].c_str(), g_meta[1].c_str(), g_meta[2].c_str(), g_meta[3].c_str(), g_meta[4].c_str(), g_meta[5].c_str());
}
static bool Patch(const char* name, std::string& s) {
    if (!strncmp(name, "=fo2 msg ", 9)) { L("lua: %s", name + 9); return true; }
    if (!strncmp(name, "=fo2 info\1", 10)) { Meta(name + 10); return true; }
    if (!_stricmp(name, "@data/scripts/main.bed")) {
        std::string p = "function fo2msg(s) loadstring('', '=fo2 msg '..tostring(s)) end\n";
        if (g_host || g_join) { // de vlaggen van de "dedicated"-route; het spel zelf ziet ze niet in zijn opdrachtregel
            p += "if type(CommandLine)=='table' then CommandLine['-lan']='1' CommandLine['-profilenr']='auto' CommandLine['";
            p += g_host ? "-host" : "-join"; p += "']='1' else fo2msg('twofly: CommandLine is geen tabel ('..type(CommandLine)..')') end\n";
        }
        s = p + s; return true;
    }
    if (!g_host && !g_join) return false;
    if (!_stricmp(name, "@data/scripts/ProfilesMenu.bed")) // eerste geldige profiel, of anders gewoon het profielmenu
        return Ins(s, "slotnr = tonumber(CommandLine[\"-profilenr\"])", "slotnr = fo2_slot() if false then ", true) && Ins(s, "slotnr = tonumber(CommandLine[\"-profilenr\"])", " end", false) &&
            (s = "function fo2_slot() for i=1,8 do local it=menu_profiles.items[i] if it and it.slot and it.slot>=0 then local d=Save.GetSaveGameInfo(it.slot) if d and d.valid and d.slot~=-1 then fo2msg('twofly: profiel '..i) return i end end end\n"
                 " fo2msg('twofly: geen profiel, eerst een profiel maken') CommandLine['-host']=nil CommandLine['-join']=nil CommandLine['-lan']=nil CommandLine['-profilenr']=nil return nil end\n" + s, true);
    if (!_stricmp(name, "@data/scripts/LanGame.bed")) {
        // Een keer maken of zoeken; daarna gedraagt het LAN-menu zich weer gewoon (het origineel sluit het spel af bij terugkeer).
        std::string go = "function fo2_go()\n local h,j=CreateGameFromCommandLine,JoinGameFromCommandLine\n CommandLine['-host']=nil CommandLine['-join']=nil CommandLine['-lan']=nil CommandLine['-profilenr']=nil\n"
            " if h then CreateSessionFromCommandLine('menu_lan_modeselect')\n"
            " elseif j then HideThinkingWindow() fo2_autojoin=10 menu_multiplayer_optimatchresults.backmenu='menu_lan_modeselect' menu_multiplayer_creategame.backmenu='menu_lan_modeselect' menu_multiplayer_lobby.backmenu='menu_lan_modeselect' EnterMenu('menu_multiplayer_optimatchresults')\n"
            " else HideThinkingWindow() end\nend\n";
        size_t a = s.find("if CreateGameFromCommandLine then"), b = s.find("Event:PostEvent(event(EVENT_QUIT))"); size_t e = b == std::string::npos ? b : s.find("end", b);
        if (a == std::string::npos || e == std::string::npos) { L("twofly: LanGame.bed niet herkend"); return false; }
        s.replace(a, e + 3 - a, "fo2_go()"); s = go + s; return true;
    }
    if (!_stricmp(name, "@data/scripts/MultiplayerMenu.bed")) {
        std::string h = "fo2_host={"; if (!g_name.empty()) h += "name=" + LuaStr(g_name) + ","; if (!g_track.empty()) h += "track=" + LuaStr(g_track) + ",";
        if (!g_mode.empty()) h += "mode=" + LuaStr(g_mode) + ","; if (!g_cars.empty()) h += "cars=" + LuaStr(g_cars) + ","; if (g_laps) h += "laps=" + std::to_string(g_laps) + ","; if (g_max) h += "max=" + std::to_string(g_max) + ",";
        h += "}\n"; size_t f = s.find("function CreateSessionFromCommandLine"); size_t c = f == std::string::npos ? f : s.find("Session:CreateSession()", f);
        if (c == std::string::npos) { L("twofly: MultiplayerMenu.bed niet herkend"); return false; }
        s.insert(c, "fo2_apply(info) "); s = h + APPLY + s; return true;
    }
    if (!_stricmp(name, "@data/scripts/MultiplayerOptiMatchResults.bed") && g_join) {
        // Zoeken tot het doel antwoordt (de hook stuurt de zoekvraag alleen naar het doel), dan meteen meedoen. Lukt het niet: gewoon dit scherm.
        bool ok = Ins(s, "if SessionList:GetNumSessions()==0 then", "if SessionList:GetNumSessions()==0 and fo2_retry() then State=\"SEARCHING\" SessionList:Refresh() ShowThinkingWindow(true)\n\t\telse", true);
        size_t d = s.find("wm.GetWindow(\"sessionlist\"):SetNumRows(SessionList:GetNumSessions())"); size_t r = d == std::string::npos ? d : s.find("RefreshGameInfo()", d);
        if (r == std::string::npos) { L("twofly: zoeklijst niet herkend"); return false; }
        s.insert(r + 17, "\n\t\t\tif fo2_autojoin then fo2_autojoin=nil fo2msg('twofly: spel gevonden, meedoen') JoinSelectedSession() end");
        Ins(s, "Network:DeleteSession()", "fo2msg('twofly: meedoen mislukt (spel vol, weg of verkeerd wachtwoord)') ", true);
        s = "function fo2_retry() if fo2_autojoin and fo2_autojoin>1 then fo2_autojoin=fo2_autojoin-1 return true end if fo2_autojoin then fo2_autojoin=nil fo2msg('twofly: geen spel gevonden op het doel; gewone zoeklijst') end return false end\n" + s;
        return ok;
    }
    return false;
}
static bool PatchLobby(const char* name, std::string& s) { // altijd, ook bij hosten via het menu: lobbygegevens voor Steam
    if (_stricmp(name, "@data/scripts/MultiplayerLobby.bed")) return false;
    size_t u = s.find("function menu_multiplayer_lobby.update"); size_t g = u == std::string::npos ? u : s.find("LatestSessionInfo = Session:GetInfo()", u);
    if (g == std::string::npos) { L("twofly: lobbyscript niet herkend"); return false; }
    s.insert(g + 37, " fo2_report(LatestSessionInfo)"); s = REPORT + s; return true;
}
static void Start() { Parse(); void* x; *(void**)&x = Iat("KERNEL32.dll", "GetCommandLineA", 0, h_GetCommandLineA); }
}
