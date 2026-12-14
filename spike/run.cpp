// Start FlatOut2.exe met hook.dll, buiten beeld (D3D9 werkt niet op een verborgen bureaublad). Gebruik: run <map> <hook.dll> <seconden> [argumenten]
#include <windows.h>
#include <stdio.h>
#include <string>
int main(int c, char** v) {
    if (c < 4) return 2;
    std::string dir = v[1], dll = v[2], cmd = "\"" + dir + "\\FlatOut2.exe\""; for (int i = 4; i < c; i++) { std::string a = v[i]; cmd += a.find(' ') != std::string::npos ? " \"" + a + "\"" : " " + a; }
    HANDLE job = CreateJobObjectA(0, 0); JOBOBJECT_EXTENDED_LIMIT_INFORMATION j = {}; j.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(job, JobObjectExtendedLimitInformation, &j, sizeof j);
    STARTUPINFOA s = {sizeof s}; s.dwFlags = STARTF_USESHOWWINDOW; s.wShowWindow = SW_SHOWNOACTIVATE; PROCESS_INFORMATION p;
    if (!CreateProcessA(0, &cmd[0], 0, 0, FALSE, CREATE_SUSPENDED | BELOW_NORMAL_PRIORITY_CLASS, 0, dir.c_str(), &s, &p)) { printf("start %lu\n", GetLastError()); return 4; }
    AssignProcessToJobObject(job, p.hProcess);
    void* m = VirtualAllocEx(p.hProcess, 0, 4096, MEM_COMMIT, PAGE_READWRITE); WriteProcessMemory(p.hProcess, m, dll.c_str(), dll.size() + 1, 0);
    HANDLE t = CreateRemoteThread(p.hProcess, 0, 0, (LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleA("kernel32"), "LoadLibraryA"), m, 0, 0);
    WaitForSingleObject(t, 15000); DWORD e = 0; GetExitCodeThread(t, &e); printf("pid %lu hook %08lX\n", p.dwProcessId, e); fflush(stdout);
    if (!e) return 5; // job sluit het spel
    ResumeThread(p.hThread);
    if (WaitForSingleObject(p.hProcess, atoi(v[3]) * 1000) == WAIT_OBJECT_0) { GetExitCodeProcess(p.hProcess, &e); printf("spel stopte zelf, code %08lX\n", e); }
    else { printf("tijd om, spel gestopt\n"); TerminateProcess(p.hProcess, 0); }
    CloseHandle(job); return 0;
}
