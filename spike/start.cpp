// De ene .exe: pakt de kleine programmadelen uit naar Documenten\My Games\FlatOut 2\bin, start het spel met de hook en laat het de grote bestanden
// uit deze .exe lezen. Instellingen en saves staan in Documenten\My Games\FlatOut 2. FO2_HOME kiest een andere map (tests).
#include <windows.h>
#include <shlobj.h>
#include <string>
#include <vector>
#include "pack.h"
typedef std::wstring W;
static W g_home;
static int Fail(const wchar_t* t) { DWORD e = GetLastError(); wchar_t b[400]; swprintf_s(b, L"%s (%lu)", t, e); if (GetEnvironmentVariableW(L"FO2_TEST", 0, 0) || wcsstr(GetCommandLineW(), L"--update-only")) { _putws(b); return 1; } MessageBoxW(0, b, L"FlatOut 2 Online", MB_ICONERROR); return 1; }
static unsigned long long Hash(const BYTE* p, size_t n) { unsigned long long h = 14695981039346656037ull; while (n--) h = (h ^ *p++) * 1099511628211ull; return h; }
static bool Slurp(const W& p, std::vector<BYTE>& b) { HANDLE f = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0); if (f == INVALID_HANDLE_VALUE) return false; DWORD n = GetFileSize(f, 0), r; b.resize(n); bool ok = !n || (ReadFile(f, b.data(), n, &r, 0) && r == n); CloseHandle(f); return ok; }
static bool Extract(HANDLE x, const pk::Entry& e, const W& p) {
    std::vector<BYTE> b; if (Slurp(p, b) && b.size() == e.size && Hash(b.data(), b.size()) == e.hash) return true;
    b.resize((size_t)e.size); if (!pk::ReadAt(x, e.off, b.data(), (DWORD)e.size) || Hash(b.data(), b.size()) != e.hash) { SetLastError(ERROR_CRC); return false; }
    W t = p + L".new"; HANDLE f = CreateFileW(t.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (f == INVALID_HANDLE_VALUE) return false; DWORD r; bool ok = WriteFile(f, b.data(), (DWORD)b.size(), &r, 0) && r == b.size(); CloseHandle(f);
    return ok && MoveFileExW(t.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING);
}
#include "update.h"
int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR args, int) {
    wchar_t exe[MAX_PATH], h[MAX_PATH]; GetModuleFileNameW(0, exe, MAX_PATH); bool test = GetEnvironmentVariableW(L"FO2_TEST", 0, 0) != 0;
    if (GetEnvironmentVariableW(L"FO2_HOME", h, MAX_PATH)) g_home = h; else { if (FAILED(SHGetFolderPathW(0, CSIDL_PERSONAL, 0, 0, h))) return Fail(L"Documents folder not found"); g_home = W(h) + L"\\My Games\\FlatOut 2"; }
    W bin = g_home + L"\\bin"; int d = SHCreateDirectoryExW(0, bin.c_str(), 0); if (d && d != ERROR_ALREADY_EXISTS && d != ERROR_FILE_EXISTS) { SetLastError(d); return Fail(L"Cannot create the folder in My Games"); }
    CreateDirectoryW((g_home + L"\\Savegame").c_str(), 0);
    bool only = wcsstr(args, L"--update-only") != 0; wchar_t a[MAX_PATH]; if (GetEnvironmentVariableW(L"FO2_APPLY", a, MAX_PATH)) return up::Apply(a, args, only);
    up::Save(g_home + L"\\version.txt", (const BYTE*)FO2_VERSION, sizeof FO2_VERSION - 1); // TwoFly leest hier de versie
    bool done = GetEnvironmentVariableW(L"FO2_UPDATED", 0, 0) != 0; SetEnvironmentVariableW(L"FO2_UPDATED", 0);
    if (only || (!done && (!test || GetEnvironmentVariableW(L"FO2_UPDATE_URL", 0, 0)))) { int u = up::Check(exe, args, test); if (u == 3) return 0; if (only) return u; }
    HANDLE x = CreateFileW(exe, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, 0, OPEN_EXISTING, 0, 0); pk::Entry e[32]; int n = x == INVALID_HANDLE_VALUE ? 0 : pk::Table(x, e, 32); if (!n) return Fail(L"This file is incomplete, download or copy it again");
    pk::Slot s1; for (int k = 0; k < 2; k++) if (pk::ReadSlot(x, k, s1) && !strcmp(s1.ver, FO2_VERSION)) for (int i = 0; i < n; i++) if (!strcmp(e[i].name, "hook.dll")) { e[i].off = pk::SLOT_AT + k * pk::SLOT_SIZE + sizeof s1; e[i].size = s1.size; e[i].hash = s1.hash; }
    for (int i = 0; i < n; i++) if (e[i].extract && !Extract(x, e[i], bin + L"\\" + W(e[i].name, e[i].name + strlen(e[i].name)))) return Fail(L"Cannot unpack the program. Is the game already running?");
    CloseHandle(x);
    SetEnvironmentVariableW(L"FO2_PACK", exe); if (!GetEnvironmentVariableW(L"FO2_STEAM", 0, 0) && !test) SetEnvironmentVariableW(L"FO2_STEAM", L"1");
    W g = bin + L"\\FlatOut2.exe", dll = bin + L"\\hook.dll", cmd = L"\"" + g + L"\" " + args; std::vector<wchar_t> c(cmd.begin(), cmd.end()); c.push_back(0);
    STARTUPINFOW s = {sizeof s}; if (test) { s.dwFlags = STARTF_USESHOWWINDOW; s.wShowWindow = SW_SHOWNOACTIVATE; } PROCESS_INFORMATION p;
    if (!CreateProcessW(g.c_str(), c.data(), 0, 0, FALSE, CREATE_SUSPENDED | (test ? BELOW_NORMAL_PRIORITY_CLASS : 0), 0, g_home.c_str(), &s, &p)) return Fail(L"Cannot start the game");
    SIZE_T z = (dll.size() + 1) * 2; void* m = VirtualAllocEx(p.hProcess, 0, z, MEM_COMMIT, PAGE_READWRITE); WriteProcessMemory(p.hProcess, m, dll.c_str(), z, 0);
    HANDLE t = CreateRemoteThread(p.hProcess, 0, 0, (LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleA("kernel32"), "LoadLibraryW"), m, 0, 0); DWORD r = 0; if (t) { WaitForSingleObject(t, 60000); GetExitCodeThread(t, &r); }
    if (!r) { TerminateProcess(p.hProcess, 1); return Fail(L"Cannot load the online part of the game"); }
    if (!test) AllowSetForegroundWindow(p.dwProcessId); ResumeThread(p.hThread); return 0;
}
