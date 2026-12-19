/* AI-assisted (Codex), original code. LGPL-2.1-or-later.
 * Extend the modal probe with an observable hide-to-destroy interval. */
#include <windows.h>
#include <stdio.h>

static void pump(void)
{
    DWORD start = GetTickCount();
    MSG msg;

    do
    {
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        Sleep(5);
    } while (GetTickCount() - start < 700);
}

static void sample(const char *phase, HWND root, HWND strip, HWND dialog)
{
    HWND owner = dialog ? GetWindow(dialog, GW_OWNER) : NULL;
    HWND active;
    RECT r = {0};

    pump();
    active = GetActiveWindow();
    GetWindowRect(strip, &r);
    printf("phase=%s owner=%s strip_owner_root=%d enabled=%d/%d active=%s strip_xy=%ld,%ld visible=%d\n",
           phase, !dialog ? "none" : owner == strip ? "strip" : owner == root ? "root" : "other",
           GetWindow(strip, GW_OWNER) == root, IsWindowEnabled(root), IsWindowEnabled(strip),
           active == strip ? "strip" : active == root ? "root" : dialog && active == dialog ? "dialog" : "other",
           r.left, r.top, IsWindowVisible(strip));
    fflush(stdout);
}

static BOOL move_strip(HWND strip)
{
    return SetWindowPos(strip, NULL, 120, 440, 480, 36, SWP_NOZORDER | SWP_NOREDRAW | SWP_NOACTIVATE);
}

static int measure(HWND root, BOOL root_first)
{
    HWND strip, dialog;

    strip = CreateWindowExA(WS_EX_LAYERED, "STATIC", "", WS_POPUP | WS_CLIPSIBLINGS | WS_CLIPCHILDREN |
                            SS_WHITERECT, 120, 440, 480, 36, root, NULL, NULL, NULL);
    if (!strip || !SetLayeredWindowAttributes(strip, 0, 255, LWA_ALPHA)) return 2;
    ShowWindow(strip, SW_SHOWNOACTIVATE);
    SetActiveWindow(strip);
    sample("active", root, strip, NULL);
    EnableWindow(root, FALSE);
    EnableWindow(strip, FALSE);
    if (!move_strip(strip)) return 3;
    sample("disabled", root, strip, NULL);
    dialog = CreateWindowExA(WS_EX_DLGMODALFRAME, "STATIC", "Owner test",
                             WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                             240, 160, 260, 180, strip, NULL, NULL, NULL);
    if (!dialog) return 4;
    SetActiveWindow(dialog);
    sample("mapped", root, strip, dialog);
    ShowWindow(dialog, SW_HIDE);
    if (root_first) EnableWindow(root, TRUE);
    EnableWindow(strip, TRUE);
    SetActiveWindow(strip);
    if (!SetWindowPos(strip, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER |
                      SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_NOSENDCHANGING)) return 5;
    sample("hidden-live", root, strip, dialog);
    if (IsWindowVisible(dialog) || !DestroyWindow(dialog)) return 7;
    EnableWindow(root, TRUE);
    SetActiveWindow(root);
    if (!move_strip(strip)) return 6;
    sample("return", root, strip, NULL);
    DestroyWindow(strip);
    return 0;
}

int main(void)
{
    HWND root;
    int ret;

    SetProcessDPIAware();
    root = CreateWindowA("STATIC", "", WS_OVERLAPPEDWINDOW | WS_VISIBLE | SS_BLACKRECT,
                         48, 48, 640, 480, NULL, NULL, NULL, NULL);
    if (!root) return 1;
    pump();
    puts("case=root-enabled-first");
    ret = measure(root, TRUE);
    if (ret) return ret;
    puts("case=strip-enabled-first");
    ret = measure(root, FALSE);
    if (ret) return ret;
    DestroyWindow(root);
    puts("measurement=complete samples=10");
    return 0;
}
