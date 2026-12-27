/* AI-assisted (Codex), original code. LGPL-2.1-or-later.
 * Character translation of fixed virtual keys, without sending keyboard input. */
#include <windows.h>
#include <stdio.h>

static void sample(HWND hwnd, HKL layout, const char *name, UINT vk, UINT scan, UINT modifier)
{
    BYTE state[256] = {0};
    WCHAR text[8] = {0};
    MSG key = {0}, out;
    UINT mapped, posted = 0, first = 0;
    int len;
    if (modifier) state[modifier] = 0x80;
    state[vk] = 0x80;
    mapped = MapVirtualKeyExW(vk, MAPVK_VK_TO_CHAR, layout);
    len = ToUnicodeEx(vk, scan & 0xff, state, text, 8, 0, layout);
    printf("phase=%s map=%04x len=%d unicode=%04x", name, mapped, len, len ? text[0] : 0);
    if (!modifier)
    {
        key.hwnd = hwnd;
        key.message = WM_KEYDOWN;
        key.wParam = vk;
        key.lParam = 1 | (scan << 16);
        TranslateMessage(&key);
        while (PeekMessageW(&out, hwnd, WM_CHAR, WM_DEADCHAR, PM_REMOVE))
        {
            if (!posted) first = (UINT)out.wParam;
            posted++;
        }
        printf(" posted=%u char=%04x", posted, first);
    }
    puts("");
}

int main(void)
{
    HWND hwnd;
    HKL layout;
    MSG msg;
    DWORD start;

    hwnd = CreateWindowExW(0, L"STATIC", L"Delete translation - leave keys released",
                           WS_OVERLAPPEDWINDOW | WS_VISIBLE, 80, 80, 480, 120,
                           NULL, NULL, GetModuleHandleW(NULL), NULL);
    if (!hwnd) return 2;
    start = GetTickCount();
    do
    {
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
        Sleep(10);
    } while (GetTickCount() - start < 1200);
    if (!IsWindow(hwnd)) return 3;
    layout = GetKeyboardLayout(0);
    printf("case=translation lang=%04x foreground=%d modifiers=%d\n",
           (unsigned)LOWORD((ULONG_PTR)layout), GetForegroundWindow()==hwnd,
           !!((GetKeyState(VK_CONTROL)|GetKeyState(VK_MENU)|GetKeyState(VK_SHIFT)) & 0x8000));
    sample(hwnd,layout,"delete",VK_DELETE,0x153,0);
    sample(hwnd,layout,"shift-delete",VK_DELETE,0x153,VK_SHIFT);
    sample(hwnd,layout,"pad-delete",VK_DELETE,0x53,0);
    sample(hwnd,layout,"insert",VK_INSERT,0x152,0);
    sample(hwnd,layout,"back",VK_BACK,0x0e,0);
    sample(hwnd,layout,"ctrl-back",VK_BACK,0x0e,VK_CONTROL);
    sample(hwnd,layout,"decimal",VK_DECIMAL,0x53,0);
    DestroyWindow(hwnd);
    puts("measurement=complete samples=7");
    return 0;
}
