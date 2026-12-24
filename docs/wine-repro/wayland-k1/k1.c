/* AI-assisted (Codex), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <GL/gl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#if defined(K1_HIDE) || defined(K1_N3)
static const BOOL hide_test = TRUE;
#else
static const BOOL hide_test = FALSE;
#endif
static BOOL alpha_helper;
static const char *role = "host";

static BOOL failure(const char *step)
{
    DWORD error = GetLastError();
    printf("diagnostic=%s failed=%s last_error=%lu\n", role, step, error);
    fflush(stdout);
    return FALSE;
}

/* GL error flags persist until queried. Never attribute a Win32 last
 * error to a GL operation. Keep setup errors visible even if drawing works. */
static unsigned gl_errors;

static BOOL check_gl(const char *stage)
{
    unsigned i;
    for (i = 0; i < 16; ++i)
    {
        GLenum code = glGetError();
        if (code == GL_NO_ERROR) return !i;
        gl_errors++;
        printf("diagnostic=%s stage=%s gl_error=0x%04x\n", role, stage, (unsigned)code);
    }
    printf("diagnostic=%s stage=%s error_limit=1\n", role, stage);
    return FALSE;
}

/* Only after a failed clear, in a helper context about to exit. No further
 * scene draws or swaps. Compare new FBOs, never mutate Wine's attachments. */
static void probe_formats(void)
{
    typedef void (APIENTRY *objects_fn)(GLsizei, GLuint *);
    typedef void (APIENTRY *bind_fn)(GLenum, GLuint);
    typedef void (APIENTRY *attach_fn)(GLenum, GLenum, GLuint, GLint);
    typedef GLenum (APIENTRY *status_fn)(GLenum);
    union { PROC proc; objects_fn call; } gen;
    union { PROC proc; bind_fn call; } bind_fb;
    union { PROC proc; attach_fn call; } attach;
    union { PROC proc; status_fn call; } status;
    static const struct { const char *name; GLint internal; GLenum external; } formats[] =
    {
        {"rgb8", GL_RGB8, GL_RGB}, {"srgb8", 0x8c41, GL_RGB},
        {"rgba8", GL_RGBA8, GL_RGBA}, {"srgb8_alpha8", 0x8c43, GL_RGBA}
    };
    const GLenum fb = 0x8d40, color = 0x8ce0;
    unsigned i, j;
#define LOAD_GL(fn, name) do { \
    fn.proc = wglGetProcAddress(name); \
    if ((uintptr_t)fn.proc <= 3 || (uintptr_t)fn.proc == UINTPTR_MAX) \
    { printf("diagnostic=helper unavailable=%s\n", name); return; } \
} while (0)
    LOAD_GL(gen, "glGenFramebuffers");
    LOAD_GL(bind_fb, "glBindFramebuffer");
    LOAD_GL(attach, "glFramebufferTexture");
    LOAD_GL(status, "glCheckFramebufferStatus");
#undef LOAD_GL
    if (!check_gl("probe_start")) return;
    for (i = 0; i < sizeof(formats) / sizeof(*formats); ++i)
    {
        GLuint id = 0, textures[2] = {0};
        printf("diagnostic=helper probe=%s\n", formats[i].name);
        gen.call(1, &id);
        if (!check_gl("probe_gen") || !id) return;
        bind_fb.call(fb, id);
        if (!check_gl("probe_bind")) return;
        glGenTextures(2, textures);
        if (!check_gl("probe_textures") || !textures[0] || !textures[1]) return;
        for (j = 0; j < 2; ++j)
        {
            GLenum result;
            glBindTexture(GL_TEXTURE_2D, textures[j]);
            if (!check_gl("texture_bind")) break;
            glTexImage2D(GL_TEXTURE_2D, 0, formats[i].internal, 240, 160, 0,
                         formats[i].external, GL_BYTE, NULL);
            glTexParameteri(GL_TEXTURE_2D, 0x813d /* GL_TEXTURE_MAX_LEVEL */, 0);
            if (!check_gl("texture_storage")) break;
            attach.call(fb, color + j, textures[j], 0);
            if (!check_gl("texture_attach")) break;
            result = status.call(fb);
            if (!check_gl("probe_status")) break;
            printf("diagnostic=helper probe=%s colors=%u status=0x%04x\n",
                   formats[i].name, j + 1, (unsigned)result);
        }
    }
}

static void failed_draw_info(void)
{
    typedef GLenum (APIENTRY *check_status_fn)(GLenum);
    union { PROC proc; check_status_fn check; } status;
    GLint viewport[4] = {0};
    glGetIntegerv(GL_VIEWPORT, viewport);
    if (check_gl("viewport"))
        printf("diagnostic=%s viewport=%dx%d\n", role, viewport[2], viewport[3]);
    status.proc = wglGetProcAddress("glCheckFramebufferStatus");
    if ((uintptr_t)status.proc > 3 && (uintptr_t)status.proc != UINTPTR_MAX)
    {
        GLenum value = status.check(0x8d40 /* GL_FRAMEBUFFER */);
        if (check_gl("framebuffer_query"))
            printf("diagnostic=%s framebuffer=0x%04x\n", role, (unsigned)value);
    }
}

static BOOL setup_gl(HWND hwnd, HDC *dc, HGLRC *rc)
{
    PIXELFORMATDESCRIPTOR pfd = {0};
    int format;
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 24;
    if (alpha_helper && !strcmp(role, "helper")) pfd.cAlphaBits = 8;
    if (!(*dc = GetDC(hwnd))) return failure("GetDC");
    format = ChoosePixelFormat(*dc, &pfd);
    if (!format) return failure("ChoosePixelFormat");
    if (!SetPixelFormat(*dc, format, &pfd)) return failure("SetPixelFormat");
    if (!(*rc = wglCreateContext(*dc))) return failure("wglCreateContext");
    if (!wglMakeCurrent(*dc, *rc)) return failure("wglMakeCurrent");
    check_gl("after_make_current");
    if (!DescribePixelFormat(*dc, format, sizeof(pfd), &pfd)) return failure("DescribePixelFormat");
    printf("diagnostic=%s format=%d generic=%d rgba=%u/%u/%u/%u depth=%u stencil=%u\n",
           role, format, !!(pfd.dwFlags & PFD_GENERIC_FORMAT), pfd.cRedBits, pfd.cGreenBits,
           pfd.cBlueBits, pfd.cAlphaBits, pfd.cDepthBits, pfd.cStencilBits);
    return TRUE;
}

static BOOL draw(HDC dc, BOOL r, BOOL g, BOOL b)
{
    check_gl("before_color");
    glClearColor(r, g, b, 1);
    if (!check_gl("glClearColor")) return FALSE;
    glClear(GL_COLOR_BUFFER_BIT);
    if (!check_gl("glClear"))
    {
        failed_draw_info();
        if (!strcmp(role, "helper")) probe_formats();
        return FALSE;
    }
    if (!SwapBuffers(dc)) return failure("SwapBuffers");
    check_gl("after_swap");
    return TRUE;
}

#define READY (WM_APP + 1)
#define STEP (WM_APP + 2)
static HWND child;
static unsigned ready;
static DWORD helper_pid;

static LRESULT CALLBACK host_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == READY)
    {
        DWORD pid = 0;
        HWND from = (HWND)lp;
        GetWindowThreadProcessId(from, &pid);
        if (wp != ready + 1 || pid != helper_pid || GetParent(from) != hwnd ||
            (child && child != from))
        {
            printf("diagnostic=host handshake=%u pid_match=%d parent_match=%d same_view=%d\n",
                   ready, pid == helper_pid, GetParent(from) == hwnd, !child || child == from);
            ready = 99;
        }
        else { child = from; ready++; }
        return 0;
    }
    if (msg == WM_CLOSE) { PostQuitMessage(1); return 0; }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static HWND gl_child(HWND host, int x, int w)
{
    HWND view = CreateWindowW(L"K1GL", NULL, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                         x, 40, w, 160, host, NULL, GetModuleHandleW(NULL), NULL);
    if (!view) { failure("CreateWindowChild"); return NULL; }
    if (!SetWindowPos(view, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE))
    {
        failure("SetWindowPosChild");
        DestroyWindow(view);
        return NULL;
    }
    return view;
}

static void cleanup(HWND hwnd, HDC dc, HGLRC rc)
{
    if (rc) wglDeleteContext(rc);
    if (dc) ReleaseDC(hwnd, dc);
    if (hwnd) DestroyWindow(hwnd);
}

/* Execute on the child owner thread. Preserve size and sibling order.
 * Only steps 1 and 4 submit GL frames. */
static BOOL visibility_step(HWND view, HDC dc, unsigned step)
{
    if (step == 1 || step == 4) return draw(dc, FALSE, step == 1, step == 4);
#ifdef K1_N3
    if (step == 3) return TRUE; /* A second observation without another change. */
    return SetWindowPos(view, NULL, 80, 40, 0, 0,
                        SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE
#ifndef K1_MOVE
                        | SWP_NOMOVE | SWP_FRAMECHANGED
#endif
                        ) || failure("quiet_position");
#else
    if (!SetWindowPos(view, NULL, 0, 0, 0, 0,
                      SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE |
                      (step == 2 ? SWP_HIDEWINDOW : SWP_SHOWWINDOW)))
        return failure("visibility");
    if (!!IsWindowVisible(view) != (step == 3)) return failure("owner_visibility");
    return TRUE;
#endif
}

static int produce(HWND host)
{
    HWND view;
    HDC dc = NULL;
    HGLRC rc = NULL;
    MSG msg;
    unsigned i;
    role = "helper";
    if (!IsWindow(host)) { failure("parent"); return 10; }
    view = gl_child(host, 40, 240);
    if (!view) return 11;
    if (!setup_gl(view, &dc, &rc)) return 12;
    for (i = 1; i <= (hide_test ? 4 : 3); i++)
    {
        if (!(hide_test ? visibility_step(view, dc, i) : draw(dc, FALSE, i != 2, i != 1))) return 20 + i;
        if (!PostMessageW(host, READY, i, (LPARAM)view)) return 30 + i;
        for (;;)
        {
            if (GetMessageW(&msg, NULL, 0, 0) <= 0) return 3;
            if (msg.hwnd == view && msg.message == STEP && msg.wParam == i) break;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    wglMakeCurrent(NULL, NULL);
    cleanup(view, dc, rc);
    printf("diagnostic=helper gl_errors=%u\n", gl_errors);
    return gl_errors ? 40 : 0;
}

/* Pump CREATE and PRESENT even when waiting for a helper handshake. */
static BOOL pump(HANDLE process, unsigned target, DWORD ms, BOOL exiting)
{
    DWORD start = GetTickCount(), status;
    MSG msg;
    do
    {
        DWORD r = MsgWaitForMultipleObjects(process ? 1 : 0, &process, FALSE, 20, QS_ALLINPUT);
        if (r == WAIT_FAILED) return failure("wait");
        if (process && r == WAIT_OBJECT_0)
            return exiting && GetExitCodeProcess(process, &status) && !status;
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT) return FALSE;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (ready == 99) return FALSE;
            if (GetTickCount() - start >= ms) break;
        }
        if (target && ready == target) return TRUE;
    } while (GetTickCount() - start < ms);
    if (target || exiting) return failure("handshake_timeout");
    return TRUE;
}

static BOOL geometry(HWND host, HWND view, int x, int w, BOOL visible)
{
    RECT r;
    POINT p = {x, 40};
    return GetParent(view) == host && !!IsWindowVisible(view) == visible && ClientToScreen(host, &p) &&
           GetWindowRect(view, &r) && r.left == p.x && r.top == p.y &&
           r.right == p.x + w && r.bottom == p.y + 160;
}

#ifdef K1_AUTO
static char color_code(COLORREF color)
{
    switch (color)
    {
    case RGB(0,0,0): return 'K';
    case RGB(255,0,0): return 'R';
    case RGB(0,255,0): return 'G';
    case RGB(0,0,255): return 'B';
    case RGB(0,255,255): return 'C';
    case RGB(255,255,0): return 'Y';
    default: return '?';
    }
}
#endif

static BOOL sample(HWND host, HWND red, HANDLE process, unsigned phase)
{
    static const char *names[] = {"green", "raised", "blue", "repaint", "cyan"};
#ifdef K1_N3
    static const char *visibility[] = {"green", "quiet", "late", "blue"};
#else
    static const char *visibility[] = {"green", "hidden", "shown", "blue", "hidden-yellow"};
#endif
    int x = 40;
    BOOL visible = !hide_test || (phase != 1 && phase != 4);
    BOOL red_top = !hide_test && phase;
    POINT pt = {0, 0};
    RECT r;
    HDC screen;
    COLORREF overlap, strip, control;
    if (!pump(process, 0, 1200, FALSE)) return failure("settle");
    if (!GetClientRect(host, &r) || r.right != 400 || r.bottom != 240 ||
        !ClientToScreen(host, &pt) || IsIconic(host)) return failure("host_geometry");
    if (!geometry(host, red, 160, 200, TRUE)) return failure("red_geometry");
#ifdef K1_N3
    visible = TRUE;
#ifdef K1_MOVE
    if (phase) x = 80;
#endif
    if (process) fprintf(stderr, "K1N3 sample %s\n", visibility[phase]);
#endif
    if (!geometry(host, child, x, 240, visible)) return failure("child_geometry");
    if (GetTopWindow(host) != (red_top ? red : child)) return failure("order");
    screen = GetDC(NULL);
    if (!screen) return failure("screen");
    overlap = GetPixel(screen, pt.x + 220, pt.y + 120);
    strip = GetPixel(screen, pt.x + 100, pt.y + 120);
#ifdef K1_N3
    control = GetPixel(screen, pt.x + 340, pt.y + 120);
    printf("edges=%s/%s old/new=%c%c\n", process ? "remote" : "local", visibility[phase],
           color_code(GetPixel(screen, pt.x + 60, pt.y + 120)),
           color_code(GetPixel(screen, pt.x + 300, pt.y + 120)));
#else
    control = GetPixel(screen, pt.x + 320, pt.y + 120);
#endif
    ReleaseDC(NULL, screen);
    printf("case=%s phase=%s top=%s overlap/strip/control_bgr=%08lx/%08lx/%08lx\n",
           process ? "remote" : "local", hide_test ? visibility[phase] : names[phase], red_top ? "red" : "producer",
           overlap, strip, control);
#ifdef K1_AUTO
    if (!GetWindowRect(host, &r)) return failure("capture_geometry");
    printf("sample=%s/%s foreground=%d outer=%ldx%ld origin=%ld,%ld colors=%c%c%c\n",
           process ? "remote" : "local", hide_test ? visibility[phase] : names[phase],
           GetForegroundWindow() == host, r.right - r.left, r.bottom - r.top,
           pt.x - r.left, pt.y - r.top, color_code(strip), color_code(overlap), color_code(control));
#endif
    fflush(stdout);
    return pump(process, 0, 1800, FALSE);
}

static int scene(BOOL remote, BOOL separate)
{
    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rect = {0, 0, 400, 240};
    HWND host = NULL, red = NULL;
    HDC dc = NULL, red_dc = NULL;
    HGLRC rc = NULL, red_rc = NULL;
    PROCESS_INFORMATION pi = {0};
    STARTUPINFOW si = {0};
    WCHAR exe[MAX_PATH], cmd[MAX_PATH + 80], *tail;
    DWORD len, status;
    int result = 1;
    role = remote ? "remote" : "local";
    ready = gl_errors = 0;
    child = NULL;
    if (!AdjustWindowRect(&rect, style, FALSE)) return 1;
    host = CreateWindowW(L"K1Host", hide_test ? (remote ? L"K1 hide remote" : L"K1 hide local") :
                         (remote ? L"K1 remote" : L"K1 local"), style | WS_VISIBLE,
                         80, 80, rect.right - rect.left, rect.bottom - rect.top,
                         NULL, NULL, GetModuleHandleW(NULL), NULL);
    if (!host) { failure("CreateWindowHost"); goto end; }
    if (!(red = gl_child(host, 160, 200)) ||
        !setup_gl(red, &red_dc, &red_rc) || !draw(red_dc, TRUE, FALSE, FALSE)) goto end;
    if (remote)
    {
        len = GetModuleFileNameW(NULL, exe, MAX_PATH);
        if (!len || len >= MAX_PATH) goto end;
        if (separate)
        {
            tail = wcsrchr(exe, L'\\');
            if (!tail || tail - exe + 1 + wcslen(L"order-helper.exe") >= MAX_PATH) goto end;
            wcscpy(tail + 1, L"order-helper.exe");
        }
        swprintf(cmd, MAX_PATH + 80, L"\"%ls\" %ls %lx", exe,
                 alpha_helper ? L"child-alpha" : L"child", (unsigned long)(uintptr_t)host);
        si.cb = sizeof(si);
        if (!CreateProcessW(exe, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi))
        {
            failure("CreateProcess");
            goto end;
        }
        CloseHandle(pi.hThread);
        helper_pid = pi.dwProcessId;
        if (!pump(pi.hProcess, 1, 15000, FALSE)) goto end;
    }
    else if (!(child = gl_child(host, 40, 240)) || !setup_gl(child, &dc, &rc) ||
             !draw(dc, FALSE, TRUE, FALSE)) goto end;
    if (hide_test)
    {
        unsigned step;
        for (step = 1; step <= 4; ++step)
        {
            if (step > 1)
            {
                if (remote)
                {
#ifdef K1_N3
                    fprintf(stderr, "K1N3 step %u\n", step);
#endif
                    if (!PostMessageW(child, STEP, step - 1, 0) ||
                        !pump(pi.hProcess, step, 15000, FALSE)) goto end;
                }
                else
                {
#ifdef K1_REPAINT
                    /* Keep the producer unbound through the quiet show sample. */
                    if (step == 4 && !wglMakeCurrent(dc, rc)) { failure("bind_producer"); goto end; }
#endif
                    if (!visibility_step(child, dc, step)) goto end;
                }
            }
            if (!sample(host, red, pi.hProcess, step - 1)) goto end;
#ifdef K1_REPAINT
            /* The exposed right edge independently identifies the new sibling frame. */
            if (step == 2)
            {
                if (IsWindowVisible(child)) { failure("still_visible"); goto end; }
                if (!wglMakeCurrent(red_dc, red_rc)) { failure("bind_sibling"); goto end; }
                if (!draw(red_dc, TRUE, TRUE, FALSE) || !sample(host, red, pi.hProcess, 4)) goto end;
            }
#endif
        }
        if (remote && (!PostMessageW(child, STEP, 4, 0) || !pump(pi.hProcess, 0, 10000, TRUE))) goto end;
        result = gl_errors != 0;
        goto end;
    }
    if (!sample(host, red, pi.hProcess, 0) ||
        !SetWindowPos(red, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE) ||
        !sample(host, red, pi.hProcess, 1)) goto end;
    if (remote)
    {
        if (!PostMessageW(child, STEP, 1, 0) || !pump(pi.hProcess, 2, 15000, FALSE)) goto end;
    }
    else if (!draw(dc, FALSE, FALSE, TRUE)) goto end;
    if (!sample(host, red, pi.hProcess, 2)) goto end;
    /* Preserve the quiet raise and first lower swap. Now refresh the upper
     * GL window, then change only the lower view from blue to cyan. */
    if (!wglMakeCurrent(red_dc, red_rc) || !draw(red_dc, TRUE, FALSE, FALSE) ||
        !sample(host, red, pi.hProcess, 3)) goto end;
    if (remote)
    {
        if (!PostMessageW(child, STEP, 2, 0) || !pump(pi.hProcess, 3, 15000, FALSE)) goto end;
    }
    else if (!wglMakeCurrent(dc, rc) || !draw(dc, FALSE, TRUE, TRUE)) goto end;
    if (!sample(host, red, pi.hProcess, 4)) goto end;
    if (remote && (!PostMessageW(child, STEP, 3, 0) || !pump(pi.hProcess, 0, 10000, TRUE))) goto end;
    result = gl_errors != 0;
end:
    printf("diagnostic=%s gl_errors=%u\n", role, gl_errors);
    if (pi.hProcess)
    {
        if (GetExitCodeProcess(pi.hProcess, &status))
            printf("diagnostic=host helper_exit=%lu ready=%u\n", status, ready);
        if (WaitForSingleObject(pi.hProcess, 0) == WAIT_TIMEOUT) TerminateProcess(pi.hProcess, 2);
        CloseHandle(pi.hProcess);
    }
    wglMakeCurrent(NULL, NULL);
    if (!remote) cleanup(child, dc, rc);
    cleanup(red, red_dc, red_rc);
    if (host) DestroyWindow(host);
    printf("case=%s sequence=%s\n", remote ? "remote" : "local", result ? "incomplete" : "complete");
    return result;
}

int main(int argc, char **argv)
{
    WNDCLASSW cls = {0};
    int local, remote;
    setvbuf(stdout, NULL, _IONBF, 0);
    SetProcessDPIAware();
    cls.hInstance = GetModuleHandleW(NULL);
    cls.style = CS_OWNDC;
    cls.lpszClassName = L"K1GL";
    cls.lpfnWndProc = DefWindowProcW;
    if (!RegisterClassW(&cls)) return 1;
    alpha_helper = argc == 3 && !strcmp(argv[1], "child-alpha");
    if (argc == 3 && (alpha_helper || !strcmp(argv[1], "child")))
        return produce((HWND)(uintptr_t)strtoull(argv[2], NULL, 16));
    alpha_helper = argc == 2 && !strcmp(argv[1], "--alpha-helper");
    if (argc > 2 || (argc == 2 && !alpha_helper && strcmp(argv[1], "--separate-helper"))) return 1;
    cls.style = 0;
    cls.lpszClassName = L"K1Host";
    cls.lpfnWndProc = host_proc;
    cls.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    if (!RegisterClassW(&cls)) return 1;
    printf("diagnostic=host request_alpha=%d\n", alpha_helper ? 8 : 0);
    local = alpha_helper ? 0 : scene(FALSE, FALSE);
    remote = scene(TRUE, argc == 2);
    printf("measurement=%s\n", local || remote ? "incomplete" : "complete");
    return local || remote;
}
