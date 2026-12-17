/* AI-assisted (Codex), original code; LGPL-2.1-or-later.
 * Extends visible-child from the win32u-remote-gl measurement. Sample the
 * composed desktop after explicit handshakes without assuming Win32 colors.
 */
#include <windows.h>
#include <GL/gl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define READY (WM_APP + 1)
#define STEP  (WM_APP + 2)
#define DRAW_ERROR (WM_APP + 3)
enum phase { GREEN, BLUE, HIDDEN, SHOWN, COVERED, UNCOVERED, HIDDEN_SWAPS, REDRAW, FINISHED };
static const char *names[] = {"green", "resize-blue", "hide-quiet", "show-quiet",
                              "cover-quiet", "uncover-quiet", "hidden-swaps", "show-redraw"};
static HWND renderer, sibling;
static unsigned phase, samples, attempts, successes, gl_errors;
static GLenum last_gl_error;

/* Vary only the producer. Keep the chosen depth and stencil sizes when available. */
static int choose_rgba8(HDC dc, DWORD required, const PIXELFORMATDESCRIPTOR *original)
{
    PIXELFORMATDESCRIPTOR pfd;
    int i, fallback = 0, count = DescribePixelFormat(dc, 0, 0, NULL);

    for (i = 1; i <= count; i++)
    {
        if (!DescribePixelFormat(dc, i, sizeof(pfd), &pfd)) continue;
        if ((pfd.dwFlags & required) != required || (pfd.dwFlags & PFD_STEREO) ||
            pfd.iPixelType != PFD_TYPE_RGBA || pfd.iLayerType != PFD_MAIN_PLANE ||
            pfd.cRedBits != 8 || pfd.cGreenBits != 8 || pfd.cBlueBits != 8 || pfd.cAlphaBits != 8)
            continue;
        if (pfd.cDepthBits == original->cDepthBits && pfd.cStencilBits == original->cStencilBits) return i;
        if (!fallback) fallback = i;
    }
    return fallback;
}

static BOOL setup_gl(HWND hwnd, HDC *dc, HGLRC *rc, BOOL rgba8)
{
    PIXELFORMATDESCRIPTOR pfd = {0};
    int format;
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 24;
    if (!(*dc = GetDC(hwnd))) return FALSE;
    format = ChoosePixelFormat(*dc, &pfd);
    if (!format) return FALSE;
    if (rgba8)
    {
        if (!DescribePixelFormat(*dc, format, sizeof(pfd), &pfd)) return FALSE;
        format = choose_rgba8(*dc, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, &pfd);
        if (!format || !DescribePixelFormat(*dc, format, sizeof(pfd), &pfd))
        {
            puts("producer_format=rgba8_unavailable");
            return FALSE;
        }
        printf("producer_format=%u/%u/%u/%u depth=%u stencil=%u\n",
               pfd.cRedBits, pfd.cGreenBits, pfd.cBlueBits, pfd.cAlphaBits, pfd.cDepthBits, pfd.cStencilBits);
        fflush(stdout);
    }
    return SetPixelFormat(*dc, format, &pfd) &&
           (*rc = wglCreateContext(*dc)) && wglMakeCurrent(*dc, *rc);
}

static BOOL draw(HDC dc, BOOL r, BOOL g, BOOL b, GLenum *error)
{
    glClearColor(r, g, b, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    *error = glGetError();
    return SwapBuffers(dc);
}

static BOOL sample(HWND owner)
{
    RECT rect;
    HDC screen;
    POINT pt;
    COLORREF pixel;
    HWND hit;

    if (!GetClientRect(renderer, &rect)) return FALSE;
    pt.x = rect.right / 2;
    pt.y = rect.bottom / 2;
    if (!ClientToScreen(renderer, &pt) || !(screen = GetDC(NULL))) return FALSE;
    pixel = GetPixel(screen, pt.x, pt.y);
    ReleaseDC(NULL, screen);
    hit = WindowFromPoint(pt);
    printf("phase=%s child_visible=%d hit=%s child_swaps=%u/%u owner_swaps=1 gl_errors=%u last_gl_error=%#x size=%ldx%ld ",
           names[phase], !!IsWindowVisible(renderer), hit == renderer ? "child" :
           hit == sibling ? "sibling" : hit == owner ? "owner" : "other",
           successes, attempts, gl_errors, last_gl_error, rect.right, rect.bottom);
    if (pixel == CLR_INVALID) puts("rgb=unavailable");
    else printf("rgb=%u,%u,%u\n", GetRValue(pixel), GetGValue(pixel), GetBValue(pixel));
    fflush(stdout);
    return TRUE;
}

static LRESULT CALLBACK owner_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == DRAW_ERROR)
    {
        gl_errors++;
        last_gl_error = (GLenum)wp;
        return 0;
    }
    if (msg == READY)
    {
        if (phase != LOWORD(wp) || phase >= FINISHED) goto failed;
        renderer = (HWND)lp;
        successes = LOBYTE(HIWORD(wp));
        attempts = HIBYTE(HIWORD(wp));
        if (phase == GREEN || phase == UNCOVERED || phase == COVERED)
        {
            if (!SetWindowPos(sibling, phase == COVERED ? HWND_TOP : HWND_BOTTOM, 0, 0, 0, 0,
                              SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE)) goto failed;
        }
        if (!SetTimer(hwnd, 1, 1200, NULL)) goto failed;
        return 0;
    }
    if (msg == WM_TIMER && wp == 1)
    {
        KillTimer(hwnd, 1);
        if (!sample(hwnd)) goto failed;
        samples++;
        if (++phase == BLUE && !SetWindowPos(hwnd, NULL, 0, 0, 420, 290,
                                              SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE)) goto failed;
        if (!PostMessageW(renderer, STEP, phase, 0)) goto failed;
        return 0;
    }
    if (msg != WM_CLOSE) return DefWindowProcW(hwnd, msg, wp, lp);
failed:
    PostQuitMessage(1);
    return 0;
}

static int render_child(HWND owner, HINSTANCE inst, BOOL rgba8)
{
    HWND child = CreateWindowW(L"OrderGL", NULL, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                               12, 12, 100, 100, owner, NULL, inst, NULL);
    HDC dc;
    HGLRC rc;
    MSG msg;
    RECT rect;
    unsigned n, i, count, tried = 0, ok = 0;
    if (!child || !setup_gl(child, &dc, &rc, rgba8)) return 1;
    for (n = GREEN; n < FINISHED; n++)
    {
        if (n == GREEN || n == BLUE)
        {
            if (!GetClientRect(owner, &rect) ||
                !MoveWindow(child, 12, 12, rect.right - 24, rect.bottom - 24, TRUE)) return 1;
        }
        if (n == HIDDEN || n == HIDDEN_SWAPS) ShowWindow(child, SW_HIDE);
        if (n == SHOWN || n == REDRAW) ShowWindow(child, SW_SHOWNA);

        /* More hidden attempts than the three 11.23 remote image slots. */
        count = n == HIDDEN_SWAPS ? 7 : (n == GREEN || n == BLUE || n == REDRAW);
        for (i = 0; i < count; ++i)
        {
            GLenum error;
            tried++;
            if (draw(dc, FALSE, n == GREEN || n == REDRAW, n != GREEN && n != REDRAW, &error)) ok++;
            if (error && !PostMessageW(owner, DRAW_ERROR, error, 0)) return 1;
        }
        if (!PostMessageW(owner, READY, MAKELONG(n, MAKEWORD(ok, tried)), (LPARAM)child)) return 1;
        for (;;)
        {
            if (GetMessageW(&msg, NULL, 0, 0) <= 0) return 1;
            if (msg.hwnd == child && msg.message == STEP && msg.wParam == n + 1) break;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(rc);
    ReleaseDC(child, dc);
    DestroyWindow(child);
    return 0;
}

int main(int argc, char **argv)
{
    WNDCLASSW cls = {0};
    PROCESS_INFORMATION pi;
    STARTUPINFOW si = {0};
    WCHAR exe[MAX_PATH], cmd[MAX_PATH + 80];
    HINSTANCE inst = GetModuleHandleW(NULL);
    HGLRC rc;
    HDC dc;
    HWND owner;
    DWORD start, wait, status, len;
    MSG msg;
    int result = 1;
    GLenum error;
    SetProcessDPIAware();
    cls.lpfnWndProc = DefWindowProcW;
    cls.lpszClassName = L"OrderGL";
    cls.style = CS_OWNDC;
    cls.hInstance = inst;
    if (!RegisterClassW(&cls)) return 1;
    if (argc == 3 && (!strcmp(argv[1], "child") || !strcmp(argv[1], "child-rgba8")))
        return render_child((HWND)(uintptr_t)strtoull(argv[2], NULL, 16), inst, !strcmp(argv[1], "child-rgba8"));
    cls.lpfnWndProc = owner_proc;
    cls.lpszClassName = L"OrderOwner";
    cls.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    cls.style = 0;
    if (!RegisterClassW(&cls)) return 1;
    owner = CreateWindowW(cls.lpszClassName, L"Remote child order", WS_OVERLAPPEDWINDOW |
                          WS_VISIBLE | WS_CLIPCHILDREN, 60, 60, 340, 250, NULL, NULL, inst, NULL);
    sibling = CreateWindowW(L"OrderGL", NULL, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0,
                            420, 290, owner, NULL, inst, NULL);
    if (!owner || !sibling || !setup_gl(sibling, &dc, &rc, FALSE) || !draw(dc, TRUE, FALSE, FALSE, &error) || error) return 1;
    len = GetModuleFileNameW(NULL, exe, MAX_PATH);
    if (!len || len >= MAX_PATH) return 1;
    /* Wine can apply EmulateModeset to a separately named copy of this EXE. */
    if (argc >= 2 && !strcmp(argv[1], "--separate-helper"))
    {
        WCHAR *tail = wcsrchr(exe, L'\\');
        if (!tail || tail - exe + 1 + wcslen(L"order-helper.exe") >= MAX_PATH) return 1;
        wcscpy(tail + 1, L"order-helper.exe");
    }
    swprintf(cmd, sizeof(cmd) / sizeof(*cmd), L"\"%ls\" %ls %llx", exe,
             argc > 1 && !strcmp(argv[argc - 1], "--rgba8") ? L"child-rgba8" : L"child",
             (unsigned long long)(uintptr_t)owner);
    si.cb = sizeof(si);
    if (!CreateProcessW(exe, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) return 1;
    CloseHandle(pi.hThread);
    start = GetTickCount();
    do
    {
        wait = MsgWaitForMultipleObjects(1, &pi.hProcess, FALSE, 100, QS_ALLINPUT);
        if (wait == WAIT_OBJECT_0)
        {
            if (GetExitCodeProcess(pi.hProcess, &status) && !status && samples == FINISHED) result = 0;
            break;
        }
        if (wait == WAIT_FAILED) break;
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT) goto done;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    } while (GetTickCount() - start < 60000);
done:
    if (WaitForSingleObject(pi.hProcess, 0) == WAIT_TIMEOUT) TerminateProcess(pi.hProcess, 2);
    CloseHandle(pi.hProcess);
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(rc);
    ReleaseDC(sibling, dc);
    DestroyWindow(owner);
    printf("measurement=%s samples=%u\n", result ? "incomplete" : "complete", samples);
    return result;
}
