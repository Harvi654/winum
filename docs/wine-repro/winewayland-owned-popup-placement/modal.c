/* AI-assisted (Codex), original code. LGPL-2.1-or-later.
 * Compare two owners of the same framed popup with both windows disabled. */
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

static int measure(HWND root, BOOL nested)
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
                             240, 160, 260, 180, nested ? strip : root, NULL, NULL, NULL);
    if (!dialog) return 4;
    SetActiveWindow(dialog);
    sample("mapped", root, strip, dialog);
    if (!move_strip(strip)) return 5;
    sample("restack", root, strip, dialog);
    DestroyWindow(dialog);
    EnableWindow(root, TRUE);
    EnableWindow(strip, TRUE);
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
    puts("case=strip");
    ret = measure(root, TRUE);
    if (ret) return ret;
    puts("case=root");
    ret = measure(root, FALSE);
    if (ret) return ret;
    DestroyWindow(root);
    puts("measurement=complete samples=10");
    return 0;
}
