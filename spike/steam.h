// Steam-laag: elke speler krijgt een virtueel adres 10.77.h.l, afgeleid van zijn SteamID.
// Op de draad is dat 127.77.h.l. Daar luistert per speler en per poort een eigen socket (doorgeefluik):
//   spel -> 127.77.h.l:poort -> Steam -> andere pc -> 127.77.(wij):poort -> spel van de ander.
// Het spel gebruikt dus gewoon zijn eigen UDP-code. Pakket via Steam: bronpoort, doelpoort (big endian), inhoud.
//
// FO2_STEAM=1 gebruikt Steam (Spacewar, AppID 480). FO2_STEAM=fake (met FO2_LOOP=n) vervangt Steam door UDP op deze pc,
// zodat alles behalve Steam zelf met twee kopieen te testen is.
#pragma once
#include <vector>
#include <string>
typedef unsigned long long u64;
namespace st {
static const DWORD VNETS = 0x0A4D0000, WNETS = 0x7F4D0000; // 10.77/16 en 127.77/16
static const char TAG[] = "flatout2-online";
static int g_mode, g_n;              // 0 uit, 1 Steam, 2 nep
static u64 g_self; static DWORD g_selfIp; static HANDLE g_ready, g_go; // g_go: Direct3D-apparaat bestaat; eerder starten laat de Steam-overlay crashen in CreateDevice
 static CRITICAL_SECTION g_lk;
static int g_lobbyType = 2;          // 2 openbaar, 1 vrienden, 3 onzichtbaar (tests)
static SOCKET g_fake = INVALID_SOCKET;
struct Peer { u64 id; DWORD ip; bool host; };
struct Relay { SOCKET s; u64 id; WORD port; };
static std::vector<Peer> g_peers; static std::vector<Relay> g_relays;
static volatile LONG g_wantList; static volatile DWORD g_hostSeen; static volatile LONG g_toSteam, g_fromSteam;

// ---- platte Steam-API (allemaal cdecl)
#pragma pack(push, 8)
struct Msg { int user, cb; BYTE* p; int n; };
struct Ident { int type, size; union { u64 id; char raw[128]; }; };
#pragma pack(pop)
#define F(r, n, ...) static r (__cdecl* n)(__VA_ARGS__);
F(int, InitFlat, char*) F(void, MDInit, void) F(int, GetPipe, void) F(void, RunFrame, int) F(bool, NextCb, int, Msg*) F(void, FreeCb, int)
F(bool, CallResult, int, u64, void*, int, int, bool*) F(void*, IfMM, void) F(void*, IfUser, void) F(void*, IfNM, void) F(u64, GetID, void*)
F(u64, CreateLobby, void*, int, int) F(void, LeaveLobby, void*, u64) F(bool, SetData, void*, u64, const char*, const char*)
F(const char*, GetData, void*, u64, const char*) F(u64, ReqList, void*) F(void, FiltStr, void*, const char*, const char*, int)
F(void, FiltDist, void*, int) F(u64, LobbyAt, void*, int) F(int, Send, void*, const Ident*, const void*, unsigned, int, int)
F(int, Recv, void*, int, void**, int) F(bool, Accept, void*, const Ident*) F(void, Release, void*) F(bool, ReqData, void*, u64)
#undef F
static void *mm, *user, *nm; static int g_pipe;
static bool Load(const char* dir) {
    char p[MAX_PATH]; sprintf_s(p, "%s\\steam_api.dll", dir); HMODULE h = LoadLibraryA(p); if (!h) { L("steam: geen steam_api.dll in %s", dir); return false; }
    bool ok = true;
#define R(v, n) { *(void**)&v = (void*)GetProcAddress(h, n); if (!v) { L("steam: %s ontbreekt", n); ok = false; } }
#define MM "SteamAPI_ISteamMatchmaking_"
#define NM "SteamAPI_ISteamNetworkingMessages_"
    R(InitFlat, "SteamAPI_InitFlat") R(MDInit, "SteamAPI_ManualDispatch_Init") R(GetPipe, "SteamAPI_GetHSteamPipe") R(RunFrame, "SteamAPI_ManualDispatch_RunFrame")
    R(NextCb, "SteamAPI_ManualDispatch_GetNextCallback") R(FreeCb, "SteamAPI_ManualDispatch_FreeLastCallback") R(CallResult, "SteamAPI_ManualDispatch_GetAPICallResult")
    R(IfMM, "SteamAPI_SteamMatchmaking_v009") R(IfNM, "SteamAPI_SteamNetworkingMessages_SteamAPI_v002") R(GetID, "SteamAPI_ISteamUser_GetSteamID")
    for (const char* n : {"SteamAPI_SteamUser_v023", "SteamAPI_SteamUser_v022", "SteamAPI_SteamUser_v021"}) if (!IfUser) *(void**)&IfUser = (void*)GetProcAddress(h, n);
    R(CreateLobby, MM "CreateLobby") R(LeaveLobby, MM "LeaveLobby") R(SetData, MM "SetLobbyData") R(GetData, MM "GetLobbyData") R(ReqList, MM "RequestLobbyList")
    R(FiltStr, MM "AddRequestLobbyListStringFilter") R(FiltDist, MM "AddRequestLobbyListDistanceFilter") R(LobbyAt, MM "GetLobbyByIndex")
    R(ReqData, MM "RequestLobbyData") R(Send, NM "SendMessageToUser") R(Recv, NM "ReceiveMessagesOnChannel") R(Accept, NM "AcceptSessionWithUser") R(Release, "SteamAPI_SteamNetworkingMessage_t_Release")
#undef R
    if (!ok || !IfUser) return false;
    SetEnvironmentVariableA("SteamAppId", "480"); SetEnvironmentVariableA("SteamGameId", "480");
    char e[1024] = ""; int r = InitFlat(e); if (r) { L("steam: starten mislukt (%d) %s", r, e); return false; }
    MDInit(); g_pipe = GetPipe(); mm = IfMM(); user = IfUser(); nm = IfNM(); if (!mm || !user || !nm) { L("steam: interfaces ontbreken"); return false; }
    g_self = GetID(user); return g_self != 0;
}
// ---- adressen: voor iedereen hetzelfde uit de SteamID te berekenen, want het spel stuurt zijn eigen adres mee in de pakketten
static DWORD IpOf(u64 id) { DWORD x = (DWORD)id * 2654435761u; return VNETS | ((x >> 24) % 254 + 1) << 8 | ((x >> 12 & 0xFFF) % 254 + 1); }
static void AddRelay(u64 id, DWORD ip, WORD port) { // binnen g_lk
    for (auto& r : g_relays) if (r.id == id && r.port == port) return;
    SOCKET s = socket(AF_INET, SOCK_DGRAM, 0); sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(port); a.sin_addr.s_addr = htonl(WNETS | (ip & 0xFFFF));
    if (bind(s, (sockaddr*)&a, sizeof a)) { L("steam: doorgeefluik poort %u mislukt (%d)", port, WSAGetLastError()); closesocket(s); return; }
    DWORD no = 0, q; WSAIoctl(s, 0x9800000C, &no, 4, 0, 0, &q, 0, 0); // SIO_UDP_CONNRESET uit
    g_relays.push_back({s, id, port});
}
static bool AddPeer(u64 id, bool host) { // binnen g_lk
    if (!id || id == g_self) return false;
    for (auto& p : g_peers) if (p.id == id) { p.host |= host; return true; }
    DWORD ip = IpOf(id); if (ip == g_selfIp) { L("steam: adres botst met het onze"); return false; }
    for (auto& p : g_peers) if (p.ip == ip) { L("steam: twee spelers met hetzelfde adres"); return false; }
    if (g_peers.size() >= 200) return false;
    g_peers.push_back({id, ip, host}); AddRelay(id, ip, 23756); AddRelay(id, ip, 23757);
    L("steam: speler erbij op 10.77.%lu.%lu%s", ip >> 8 & 255, ip & 255, host ? " (host)" : ""); return true;
}
static void Out(u64 id, WORD sp, WORD dp, const char* d, int n) {
    char b[2048]; if (n < 0 || n > 2000) return; b[0] = sp >> 8; b[1] = (char)sp; b[2] = dp >> 8; b[3] = (char)dp; memcpy(b + 4, d, n); InterlockedIncrement(&g_toSteam);
    if (g_mode == 2) { sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons((WORD)(24800 + (id & 0xF))); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); sendto(g_fake, b, n + 4, 0, (sockaddr*)&a, sizeof a); return; }
    Ident i = {}; i.type = 16; i.size = 8; i.id = id; Send(nm, &i, b, n + 4, 1 | 32, 0); // onbetrouwbaar zonder Nagle, sessie herstellen
}
static void In(u64 from, const char* b, int n) {
    if (n < 4) return; WORD sp = (BYTE)b[0] << 8 | (BYTE)b[1], dp = (BYTE)b[2] << 8 | (BYTE)b[3];
    if (dp != 23756 && dp != 23757) return; // alleen het spel, geen andere programma's op deze pc
    EnterCriticalSection(&g_lk); SOCKET s = INVALID_SOCKET; if (AddPeer(from, false)) { AddRelay(from, IpOf(from), sp); for (auto& r : g_relays) if (r.id == from && r.port == sp) s = r.s; } LeaveCriticalSection(&g_lk);
    if (s == INVALID_SOCKET) return; InterlockedIncrement(&g_fromSteam);
    sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(dp); a.sin_addr.s_addr = htonl(0x7F000000 | (g_mode == 2 ? g_n : 1)); sendto(s, b + 4, n - 4, 0, (sockaddr*)&a, sizeof a);
}
// Broadcast van het spel: een zoekvraag (0x18) gaat ook naar de hosts van alle gevonden lobby's, het antwoord van een host (0x19, ook een
// broadcast) naar iedereen die ons via Steam al iets stuurde. Geeft true als het pakket niet het LAN op hoeft: het antwoord op onze eigen peiling.
static const char TOKEN[9] = "FO2PEIL!"; // het spel stuurt deze 8 bytes ongewijzigd terug
static bool Search(SOCKET s, WORD dp, const char* d, int n) {
    bool answer = n > 36 && (BYTE)d[22] == 0x19; if (answer) { g_hostSeen = GetTickCount(); if (!memcmp(d + 28, TOKEN, 8)) return true; }
    sockaddr_in a = {}; int l = sizeof a; getsockname(s, (sockaddr*)&a, &l); if (!answer) InterlockedExchange(&g_wantList, 1);
    EnterCriticalSection(&g_lk); std::vector<u64> h; for (auto& p : g_peers) if (p.host || answer) h.push_back(p.id); LeaveCriticalSection(&g_lk);
    for (u64 i : h) { if (tf::g_pw && !tf::g_host) { char p[16]; memcpy(p, "FO2AUTH1", 8); memcpy(p + 8, &tf::g_pwHash, 8); Out(i, ntohs(a.sin_port), dp, p, 16); } Out(i, ntohs(a.sin_port), dp, d, n); } return false;
}
// ---- host je zelf? We stellen het spel dezelfde zoekvraag als een andere speler; antwoordt het, dan staat er een spel open.
static SOCKET g_probe = INVALID_SOCKET;
static DWORD ProbeAddr() { return WNETS | 0xFF01; } // 127.77.255.1: buiten het bereik van IpOf
static void Probe() {
    static const BYTE q[] = {0x22,0, 1,2,3,4, 0,0,0,0, 'F','O','1','4', 0,0,0,0,0,0,0,0, 0x18,0x0C, 0,0,0,0, 'F','O','2','P','E','I','L','!'};
    sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(23757); a.sin_addr.s_addr = htonl(0x7F000000 | (g_mode == 2 ? g_n : 1)); sendto(g_probe, (const char*)q, sizeof q, 0, (sockaddr*)&a, sizeof a);
}
static DWORD WINAPI FromGame(void*) {
    for (;;) {
        fd_set f; FD_ZERO(&f); EnterCriticalSection(&g_lk); std::vector<Relay> v = g_relays; LeaveCriticalSection(&g_lk);
        FD_SET(g_probe, &f); for (auto& r : v) if (f.fd_count < FD_SETSIZE) FD_SET(r.s, &f);
        timeval t = {0, 50000}; if (select(0, &f, 0, 0, &t) <= 0) continue;
        char b[2048]; sockaddr_in a; int l = sizeof a, n;
        if (FD_ISSET(g_probe, &f)) recvfrom(g_probe, b, sizeof b, 0, (sockaddr*)&a, &l); // afvoer voor pakketten die nergens heen hoeven
        for (auto& r : v) if (FD_ISSET(r.s, &f)) { l = sizeof a; if ((n = recvfrom(r.s, b, sizeof b, 0, (sockaddr*)&a, &l)) > 0) Out(r.id, ntohs(a.sin_port), r.port, b, n); }
    }
}
static u64 g_lobby, g_cCreate, g_cList;
// ---- lobbygegevens voor TwoFly (naast game, proto en owner). Nep-Steam heeft geen lobby's: daar gaan ze naar het logboek en lobby.txt.
static bool g_fakeLobby; static std::string g_set[10]; static LONG g_setVer = -1; static int g_racing = -1;
static const char* const KEYS[10] = {"name", "ver", "map", "mode", "cars", "laps", "players", "max", "pw", "state"};
static void Meta(bool all) {
    bool racing = !InMenu(); LONG v = tf::g_metaVer; if (!all && v == g_setVer && racing == (g_racing == 1)) return; g_setVer = v; g_racing = racing;
    std::string m[7]; EnterCriticalSection(&tf::g_mk); for (int i = 0; i < 7; i++) m[i] = tf::g_meta[i]; LeaveCriticalSection(&tf::g_mk);
    std::string val[10] = {!tf::g_name.empty() ? tf::g_name : !m[6].empty() ? m[6] : "FlatOut 2", FO2_VERSION, m[0], m[1], m[2], m[3], m[4], m[5], tf::g_pw && tf::g_host ? "1" : "0", racing ? "racing" : "open"};
    std::string f; for (int i = 0; i < 10; i++) { if (all || val[i] != g_set[i]) { g_set[i] = val[i]; if (g_mode == 1 && g_lobby) SetData(mm, g_lobby, KEYS[i], val[i].c_str()); } f += std::string(KEYS[i]) + "=" + val[i] + "\n"; }
    L("steam: lobbygegevens %s", f.c_str()); for (char& c : f) if (c == '\n') c = ' ';
    if (g_mode == 2) { char p[MAX_PATH]; sprintf_s(p, "%s\\lobby.txt", g_dir); FILE* o = _fsopen(p, "w", 0x20); if (o) { fprintf(o, "game=%s\nproto=1\nowner=%llu\ntype=%d\n", TAG, g_self, g_lobbyType); for (int i = 0; i < 10; i++) fprintf(o, "%s=%s\n", KEYS[i], g_set[i].c_str()); fclose(o); } }
}
static u64 g_joinOwner; static DWORD g_joinAsk;
static void Result(u64 c) {
    BYTE b[64] = {}; bool bad = false;
    if (c == g_cCreate) { g_cCreate = 0; if (CallResult(g_pipe, c, b, sizeof b, 513, &bad) && !bad && *(int*)b == 1) { g_lobby = *(u64*)(b + 8); char o[24]; sprintf_s(o, "%llu", g_self); SetData(mm, g_lobby, "game", TAG); SetData(mm, g_lobby, "proto", "1"); SetData(mm, g_lobby, "owner", o); g_wantList = 1; L("steam: lobby gemaakt (type %d)", g_lobbyType); Meta(true); } else L("steam: lobby maken mislukt (%d)", *(int*)b); }
    else if (c == g_cList) { g_cList = 0; if (!CallResult(g_pipe, c, b, sizeof b, 510, &bad) || bad) return; unsigned n = *(unsigned*)b; static unsigned last = ~0u; if (n != last) { last = n; L("steam: %u lobby's gevonden", n); }
        if (tf::g_join) return; EnterCriticalSection(&g_lk); for (auto& p : g_peers) p.host = false; for (unsigned i = 0; i < n; i++) { u64 q = LobbyAt(mm, i); if (q == g_lobby && q) { static bool once; if (!once) { once = true; L("steam: eigen lobby staat in de lijst"); } } AddPeer(_strtoui64(GetData(mm, q, "owner"), 0, 10), true); } LeaveCriticalSection(&g_lk); }
}
static DWORD WINAPI Main(void* dir) {
    WSADATA w; WSAStartup(0x202, &w);
    if (g_mode == 2) { g_self = 0x0110000100000000ull + 0x1000 + g_n; g_fake = socket(AF_INET, SOCK_DGRAM, 0); sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons((WORD)(24800 + g_n)); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); if (bind(g_fake, (sockaddr*)&a, sizeof a)) L("nep-steam: bind mislukt"); DWORD no = 0, q; WSAIoctl(g_fake, 0x9800000C, &no, 4, 0, 0, &q, 0, 0); u_long nb = 1; ioctlsocket(g_fake, FIONBIO, &nb); }
    else if (WaitForSingleObject(g_go, 60000), !Load((char*)dir)) { g_mode = 0; SetEvent(g_ready); return 0; }
    g_selfIp = IpOf(g_self); g_probe = socket(AF_INET, SOCK_DGRAM, 0); { sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(ProbeAddr()); a.sin_port = htons((WORD)(g_mode == 2 ? 24900 + g_n : 24900)); if (bind(g_probe, (sockaddr*)&a, sizeof a)) L("steam: peiling mislukt (%d)", WSAGetLastError()); DWORD no = 0, q; WSAIoctl(g_probe, 0x9800000C, &no, 4, 0, 0, &q, 0, 0); }
    if (g_mode == 2) { EnterCriticalSection(&g_lk); for (int i = 2; i <= 3; i++) if (i != g_n) AddPeer(0x0110000100000000ull + 0x1000 + i, tf::g_join != 2 || tf::g_joinId == 0x0110000100000000ull + 0x1000 + i); LeaveCriticalSection(&g_lk); }
    L("steam: klaar (%s), ons adres 10.77.%lu.%lu", g_mode == 2 ? "nep" : "Spacewar", g_selfIp >> 8 & 255, g_selfIp & 255); SetEvent(g_ready);
    timeBeginPeriod(1); CreateThread(0, 0, FromGame, 0, 0, 0); DWORD tProbe = 0, tList = 0, tLog = 0; bool hosting = false;
    for (;;) {
        DWORD now = GetTickCount();
        if (g_mode == 2) { char b[2100]; sockaddr_in a; int l = sizeof a, n; while ((n = recvfrom(g_fake, b, sizeof b, 0, (sockaddr*)&a, &l)) > 0) { In(0x0110000100000000ull + 0x1000 + (ntohs(a.sin_port) - 24800), b, n); l = sizeof a; } }
        else {
            RunFrame(g_pipe); Msg m; while (NextCb(g_pipe, &m)) { if (m.cb == 703) Result(*(u64*)m.p); else if (m.cb == 1251) { Ident i; memcpy(&i, m.p, sizeof i); if (i.type == 16) Accept(nm, &i); } else if (m.cb == 1252) L("steam: verbinding met een speler mislukt"); else if (m.cb == 505 && tf::g_join == 2 && !g_joinOwner && *(u64*)m.p == tf::g_joinId) { const char* o = GetData(mm, tf::g_joinId, "owner"); u64 w = o ? _strtoui64(o, 0, 10) : 0; const char* pw = GetData(mm, tf::g_joinId, "pw"); if (w) { g_joinOwner = w; EnterCriticalSection(&g_lk); AddPeer(w, true); LeaveCriticalSection(&g_lk); L("steam: lobby van -join gevonden%s", pw && *pw == '1' && !tf::g_pw ? " (vraagt een wachtwoord, -password ontbreekt)" : ""); } else L("steam: lobby van -join heeft (nog) geen eigenaar"); } FreeCb(g_pipe); }
            void* q[64]; int n = Recv(nm, 0, q, 64); for (int i = 0; i < n; i++) { BYTE* r = (BYTE*)q[i]; In(*(u64*)(r + 24), *(char**)r, *(int*)(r + 4)); Release(r); }
            if (tf::g_join == 2 && !g_joinOwner && now - g_joinAsk > 3000) { g_joinAsk = now; if ((tf::g_joinId >> 52) == 0x011) { g_joinOwner = tf::g_joinId; EnterCriticalSection(&g_lk); AddPeer(g_joinOwner, true); LeaveCriticalSection(&g_lk); L("steam: -join is een speler, geen lobby"); } else ReqData(mm, tf::g_joinId); }
            if (!tf::g_join && !g_cList && ((g_wantList && now - tList > 2000) || (g_lobbyType == 3 && g_lobby && now - tList > 4000))) { g_wantList = 0; tList = now; FiltStr(mm, "game", TAG, 0); FiltStr(mm, "proto", "1", 0); FiltDist(mm, 3); g_cList = ReqList(mm); }
        }
        if (now - tProbe > 2000) { tProbe = now; Probe(); }
        bool h = g_hostSeen && now - g_hostSeen < 7000; if (h != hosting) { hosting = h; L("steam: spel staat %s", h ? "open" : "niet meer open"); }
        bool racing = !InMenu(); // tijdens de race antwoordt het spel niet op zoekvragen; de lobby blijft dan staan met state=racing
        if (g_mode == 1) { if (h && !g_lobby && !g_cCreate) g_cCreate = CreateLobby(mm, g_lobbyType, 8); if (!h && !racing && g_lobby) { LeaveLobby(mm, g_lobby); g_lobby = 0; L("steam: lobby gesloten"); } if (g_lobby) Meta(false); }
        if (g_mode == 2) { if (h && !g_fakeLobby) { g_fakeLobby = true; L("nep-steam: lobby gemaakt (type %d)", g_lobbyType); Meta(true); } if (!h && !racing && g_fakeLobby) { g_fakeLobby = false; L("nep-steam: lobby gesloten"); } if (g_fakeLobby) Meta(false); }
        if (now - tLog > 20000) { tLog = now; L("steam: pakketten uit %ld, in %ld", g_toSteam, g_fromSteam); }
        Sleep(1);
    }
}
static void Start(const char* dir, int loop) {
    char v[16] = ""; GetEnvironmentVariableA("FO2_STEAM", v, 16); g_mode = !strcmp(v, "fake") && loop ? 2 : *v == '1' ? 1 : 0; if (!g_mode) return; g_n = loop;
    if (tf::g_host == 1 || tf::g_join == 1) { L("steam: uit (-host/-join lan maakt geen Steam-lobby)"); g_mode = 0; return; }
    if (tf::g_who >= 0) g_lobbyType = tf::g_who; if (GetEnvironmentVariableA("FO2_LOBBY", v, 16)) g_lobbyType = atoi(v);
    static char d[MAX_PATH]; strcpy_s(d, dir); InitializeCriticalSection(&g_lk); g_ready = CreateEventA(0, TRUE, FALSE, 0); g_go = CreateEventA(0, TRUE, FALSE, 0); CreateThread(0, 0, Main, d, 0, 0);
}
static bool On() { if (!g_mode) return false; WaitForSingleObject(g_ready, 10000); return g_mode != 0; }
}
