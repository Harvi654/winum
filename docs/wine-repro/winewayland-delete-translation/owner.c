/* AI-assisted (Codex), original code. LGPL-2.1-or-later.
 * Observe focus and classify child owners without reading titles or input. */
#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <string.h>

static DWORD pid;
static FILE *map;
static HWND ids[128];
static unsigned count;

static const char *kind(HWND hwnd)
{
    WCHAR name[256];
    if (!GetClassNameW(hwnd,name,256)) return "unknown";
    if (!wcsncmp(name,L"HwndWrapper",11)) return "wpf";
    if (!wcsncmp(name,L"Chrome_",7)) return "chrome";
    if (!wcsncmp(name,L"Afx:",4)) return "afx";
    if (!lstrcmpiW(name,L"Edit")) return "edit";
    return "other";
}

static const char *process(DWORD id)
{
    WCHAR path[1024], *base;
    DWORD size = 1024;
    HANDLE h;
    BOOL ok;
    if (id == pid) return "acad";
    h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,id);
    if (!h) return "unknown";
    ok = QueryFullProcessImageNameW(h,0,path,&size);
    CloseHandle(h);
    if (!ok) return "unknown";
    base = wcsrchr(path,L'\\');
    if (!lstrcmpiW(base ? base+1 : path,L"msedgewebview2.exe")) return "webview2";
    return "other";
}

static BOOL CALLBACK child(HWND hwnd, LPARAM param)
{
    DWORD id = 0, tid = GetWindowThreadProcessId(hwnd,&id);
    if (tid && tid != (DWORD)param)
        fprintf(map,"%p %s %s\n",(void *)hwnd,process(id),kind(hwnd));
    return TRUE;
}

int main(int argc, char **argv)
{
    PROCESSENTRY32W pe = {0};
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    DWORD start, last_map = 0;
    unsigned found = 0, samples = 0, i;
    HWND prev = NULL;
    if (snap == INVALID_HANDLE_VALUE) return 2;
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap,&pe)) do
    {
        if (!lstrcmpiW(pe.szExeFile,L"acad.exe")) { pid = pe.th32ProcessID; found++; }
    } while (Process32NextW(snap,&pe));
    CloseHandle(snap);
    if (found != 1) { printf("acad_count=%u need=1\n",found); return 2; }
    if (argc == 2 && !strcmp(argv[1],"watch"))
    {
        map = fopen("owners.local","w");
        if (!map) return 3;
    }
    start = GetTickCount();
    while (GetTickCount()-start < 25000)
    {
        GUITHREADINFO info = {0};
        DWORD id = 0, tid, now;
        HWND fg, focus, root;
        Sleep(25);
        fg = GetForegroundWindow();
        if (!fg || !(tid = GetWindowThreadProcessId(fg,&id)) || id != pid) continue;
        now = GetTickCount()-start;
        root = GetAncestor(fg,GA_ROOTOWNER);
        if (map && root && (!last_map || now-last_map >= 2000))
        {
            EnumChildWindows(root,child,GetWindowThreadProcessId(root,NULL));
            fflush(map);
            last_map = now;
        }
        info.cbSize = sizeof(info);
        if (!GetGUIThreadInfo(tid,&info) || !(focus=info.hwndFocus)) continue;
        samples++;
        if (prev == focus || count >= 128) continue;
        prev = focus;
        for (i=0;i<count && ids[i]!=focus;i++) {}
        if (i == count) ids[count++] = focus;
        printf("focus_ms=%lu W%u kind=%s root=%d\n",now,i+1,kind(focus),focus==root);
    }
    if (map) fclose(map);
    printf("focus_samples=%u\n",samples);
    return samples ? 0 : 4;
}
