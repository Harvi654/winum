/* Windows change their order while threads and another process draw into them.
 *
 * Four child windows, each drawn by its own thread, one more by another process, and an owned popup. For SECONDS
 * the main thread raises, lowers, moves, hides and shows them, and now and then hides the main window or gives a
 * child another parent for a moment. It hangs if two locks are taken in different orders. A watchdog tells.
 *
 * order-race.exe [SECONDS] [still]    still: change nothing, for the cost of a frame
 *
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHILDREN 4
static const char *volatile stage = "changes";
static volatile LONG running = 1, watching = 1, frames[CHILDREN + 1], beat;

static void draw(HWND hwnd, volatile LONG *count, float red)
{
    PIXELFORMATDESCRIPTOR pfd = {sizeof(pfd), 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 24};
    HDC hdc = GetDC(hwnd);
    HGLRC context;

    if (!SetPixelFormat(hdc, ChoosePixelFormat(hdc, &pfd), &pfd) || !(context = wglCreateContext(hdc)) || !wglMakeCurrent(hdc, context))
    {
        printf("INVALID no OpenGL, error %lu\n", GetLastError());
        fflush(stdout);
        ExitProcess(2);
    }
    while (running && IsWindow(hwnd))
    {
        glClearColor(red, 0.5f, *count % 2, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        SwapBuffers(hdc);
        InterlockedIncrement(count);
    }
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(context);
    ReleaseDC(hwnd, hdc);
}

static HWND children[CHILDREN + 1];

static DWORD WINAPI draw_thread(void *arg)
{
    int i = (int)(INT_PTR)arg;
    draw(children[i], &frames[i], i / 4.0f);
    return 0;
}

static DWORD WINAPI watchdog(void *arg)
{
    LONG last = -1;
    int same = 0;

    while (watching)
    {
        Sleep(1000);
        same = beat == last ? same + 1 : 0;
        last = beat;
        if (same < 15) continue;
        printf("HANG in %s after %ld changes, frames %ld %ld %ld %ld\n", stage, beat, frames[0], frames[1], frames[2], frames[3]);
        fflush(stdout);
        TerminateProcess(GetCurrentProcess(), 3);
    }
    return 0;
}

static void pump(void)
{
    MSG msg;
    while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&msg);
}

int main(int argc, char **argv)
{
    DWORD seconds = argc > 1 ? atoi(argv[1]) : 20, start, elapsed;
    BOOL still = argc > 2 && !strcmp(argv[2], "still");
    WNDCLASSA wc = {CS_OWNDC, DefWindowProcA, 0, 0, GetModuleHandleA(NULL), 0, LoadCursorA(0, (const char *)IDC_ARROW), (HBRUSH)(COLOR_WINDOW + 1), 0, "order-race"};
    PROCESS_INFORMATION pi = {0};
    STARTUPINFOA si = {sizeof(si)};
    HANDLE threads[CHILDREN];
    char command[MAX_PATH + 64], path[MAX_PATH];
    HWND main_window, popup, panel;
    LONG value = 1;
    DWORD code = 0;
    int i;

    if (argc > 2 && !strcmp(argv[1], "draw"))
    {
        volatile LONG count = 0;
        draw((HWND)(LONG_PTR)atoi(argv[2]), &count, 1);
        printf("other process: %ld frames\n", count);
        return 0;
    }

    RegisterClassA(&wc);
    main_window = CreateWindowA("order-race", "order-race", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE, 60, 60, 640, 480, 0, 0, 0, 0);
    panel = CreateWindowA("order-race", "", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0, 300, 400, main_window, 0, 0, 0);
    for (i = 0; i <= CHILDREN; i++)
        children[i] = CreateWindowA("order-race", "", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 20 + 60 * i, 20 + 40 * i, 200, 160, main_window, 0, 0, 0);
    popup = CreateWindowA("order-race", "", WS_POPUP | WS_BORDER, 200, 200, 120, 90, main_window, 0, 0, 0);
    pump();

    CreateThread(NULL, 0, watchdog, NULL, 0, NULL);
    for (i = 0; i < CHILDREN; i++) threads[i] = CreateThread(NULL, 0, draw_thread, (void *)(INT_PTR)i, 0, NULL);
    GetModuleFileNameA(NULL, path, sizeof(path));
    snprintf(command, sizeof(command), "\"%s\" draw %d", path, (int)(LONG_PTR)children[CHILDREN]);
    if (!CreateProcessA(NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) printf("INVALID no other process, error %lu\n", GetLastError());

    srand(1);
    start = GetTickCount();
    while ((elapsed = GetTickCount() - start) < seconds * 1000)
    {
        HWND hwnd = children[rand() % (CHILDREN + 1)];
        UINT flags = SWP_NOACTIVATE | SWP_NOSIZE | SWP_ASYNCWINDOWPOS;

        InterlockedIncrement(&beat);
        pump();
        if (still) { Sleep(10); continue; }
        switch (rand() % 10)
        {
        case 0: case 1: case 2: SetWindowPos(hwnd, HWND_TOP, 0, 0, 0, 0, flags | SWP_NOMOVE); break;
        case 3: case 4: SetWindowPos(hwnd, HWND_BOTTOM, 0, 0, 0, 0, flags | SWP_NOMOVE); break;
        case 5: SetWindowPos(hwnd, 0, rand() % 400, rand() % 250, 0, 0, flags | SWP_NOZORDER); break;
        case 6: ShowWindowAsync(hwnd, IsWindowVisible(hwnd) ? SW_HIDE : SW_SHOWNA); break;
        case 7: ShowWindow(popup, IsWindowVisible(popup) ? SW_HIDE : SW_SHOWNA); break;
        case 8: if (!(rand() % 10)) { ShowWindow(main_window, SW_HIDE); pump(); ShowWindow(main_window, SW_SHOW); } break;
        case 9: if (hwnd != children[CHILDREN]) SetParent(hwnd, GetParent(hwnd) == main_window ? panel : main_window); break;
        }
        Sleep(rand() % 8);
    }
    InterlockedExchange(&running, 0);
    stage = "the end of the threads";
    for (i = 0; i < CHILDREN; i++)
        while (MsgWaitForMultipleObjects(1, &threads[i], FALSE, INFINITE, QS_ALLINPUT) == WAIT_OBJECT_0 + 1) pump();
    stage = "the end of the window";
    DestroyWindow(main_window);
    stage = "the end of the other process";
    while (MsgWaitForMultipleObjects(1, &pi.hProcess, FALSE, 10000, QS_ALLINPUT) == WAIT_OBJECT_0 + 1) pump();
    watching = 0;
    GetExitCodeProcess(pi.hProcess, &code);
    for (i = 0; i < CHILDREN; i++) if (!frames[i]) value = 0;
    printf("%s %ld changes, frames per second %ld %ld %ld %ld, other process ended with %lu\n", value && !code ? "ok" : "FAILED", beat,
           frames[0] * 1000 / elapsed, frames[1] * 1000 / elapsed, frames[2] * 1000 / elapsed, frames[3] * 1000 / elapsed, code);
    return !value || code;
}
