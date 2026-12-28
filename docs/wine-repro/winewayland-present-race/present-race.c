/* Is an image still cut when giving it to the display fails, or when the window changes at that moment?
 *
 * present-race.exe FILE       FILE is the one that WINUM_PRESENT_TEST names for Wine. present-race.py looks at the screen.
 *
 * Needs a build with patches/debug/winewayland-present-test, which lets a present fail or wait between two steps.
 * A green OpenGL child is larger than its blue parent. No green point may be seen outside of the parent.
 *
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <GL/gl.h>
#include <stdio.h>
#include <string.h>

static HWND window, panel, child;
static HGLRC context;
static const char *file_name;
static int current;

static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_PAINT)
    {
        static const RECT marker = {0, 0, 16, 16};
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        HBRUSH brush = CreateSolidBrush(RGB(250, 250, 0));
        FillRect(hdc, &marker, brush);
        DeleteObject(brush);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

static void pump(DWORD ms)
{
    DWORD start = GetTickCount();
    MSG msg;

    do
    {
        while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&msg);
        Sleep(5);
    } while (GetTickCount() - start < ms);
}

static void hook(const char *text)
{
    static int count;
    FILE *file = fopen(file_name, "w");
    if (!file) { printf("INVALID can't write %s\n", file_name); ExitProcess(2); }
    /* the number makes each one new */
    fprintf(file, "%s #%d", text, ++count);
    fclose(file);
}

static BOOL draw(void)
{
    HDC hdc = GetDC(child);
    RECT rect;
    BOOL ret;

    GetClientRect(child, &rect);
    ret = wglMakeCurrent(hdc, context);
    glViewport(0, 0, rect.right, rect.bottom);
    glClearColor(0, 200 / 255.0f, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    ret = ret && SwapBuffers(hdc);
    wglMakeCurrent(NULL, NULL);
    ReleaseDC(child, hdc);
    return ret;
}

static DWORD WINAPI draw_thread(void *arg)
{
    return draw();
}

/* full: all of the parent has to be green */
static void look(const char *name, BOOL full)
{
    RECT rect;
    char line[16];

    pump(500);
    GetClientRect(panel, &rect);
    MapWindowPoints(panel, window, (POINT *)&rect, 2);
    printf("CASE %d %ld %ld %ld %ld %d %s\n", ++current, rect.left, rect.top, rect.right, rect.bottom, full, name);
    fflush(stdout);
    if (!fgets(line, sizeof(line), stdin)) { printf("INVALID no answer\n"); ExitProcess(2); }
}

static void set_size(HWND hwnd, int width, int height)
{
    SetWindowPos(hwnd, 0, 0, 0, width, height, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

int main(int argc, char **argv)
{
    PIXELFORMATDESCRIPTOR pfd = {sizeof(pfd), 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 32};
    WNDCLASSA wc = {CS_OWNDC, window_proc, 0, 0, GetModuleHandleA(NULL), 0, LoadCursorA(0, (const char *)IDC_ARROW), CreateSolidBrush(RGB(90, 90, 90)), 0, "present-race"};
    WNDCLASSA panel_class = {0, DefWindowProcA, 0, 0, GetModuleHandleA(NULL), 0, 0, CreateSolidBrush(RGB(0, 0, 200)), 0, "present-race-panel"};
    HANDLE thread;
    HDC hdc;
    int i;

    if (argc < 2) { printf("INVALID no file\n"); return 2; }
    file_name = argv[1];
    hook("none");
    RegisterClassA(&wc);
    RegisterClassA(&panel_class);
    window = CreateWindowA("present-race", "present-race", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE, 60, 40, 700, 520, 0, 0, 0, 0);
    panel = CreateWindowA("present-race-panel", "", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 40, 40, 300, 250, window, 0, 0, 0);
    child = CreateWindowA("present-race", "", WS_CHILD | WS_VISIBLE, 0, 0, 500, 400, panel, 0, 0, 0);
    hdc = GetDC(child);
    if (!child || !SetPixelFormat(hdc, ChoosePixelFormat(hdc, &pfd), &pfd) || !(context = wglCreateContext(hdc)))
    {
        printf("INVALID no OpenGL window\n");
        return 2;
    }
    ReleaseDC(child, hdc);
    printf("CASES 9\n");
    pump(500);
    draw(); draw();
    look("two images", TRUE);

    /* 1: the host fails while the size changes, and the window doesn't draw any more */
    hook("fail");
    set_size(child, 520, 420);
    pump(200);
    draw();
    look("the third has another size and fails", FALSE);
    set_size(panel, 200, 150);
    look("then the parent is made smaller", FALSE);
    set_size(panel, 320, 260);
    look("and larger", FALSE);
    hook("none");
    draw(); draw();
    look("images again", TRUE);

    /* 2: the same size, so the old image is still cut as it should be */
    hook("fail");
    draw();
    set_size(panel, 220, 160);
    look("fails with the same size, parent smaller", TRUE);
    hook("none");
    draw();

    /* 3: the window changes between the commit of the host and the return to the driver */
    for (i = 0; i < 3; i++)
    {
        static const char *names[] = {"maximized during a present", "restored during a present", "parent larger during a present"};
        hook("after 1500");
        thread = CreateThread(NULL, 0, draw_thread, NULL, 0, NULL);
        pump(500);
        if (i < 2)
        {
            ShowWindow(window, i ? SW_RESTORE : SW_MAXIMIZE);
            set_size(panel, i ? 210 : 260, i ? 150 : 200);
        }
        else set_size(panel, 330, 270);
        pump(700);
        if (WaitForSingleObject(thread, 0) != WAIT_TIMEOUT) printf("INVALID the present didn't wait\n");
        WaitForSingleObject(thread, 5000);
        CloseHandle(thread);
        hook("none");
        look(names[i], TRUE);
    }
    return 0;
}
