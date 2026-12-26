/* batch.c - many windows of another process that end, and what it costs to draw into them. AI-assisted (Claude), LGPL-2.1-or-later.
 *
 *   batch.exe [WINDOWS]
 *
 * The first process owns the windows. A child process draws into all of them, then into one that stays. The windows are destroyed, and
 * the child looks at its handles: at once, after a second in which it does nothing, and after it has drawn into the one that stays.
 * Then the time of glViewport() and of a whole small frame, with one thread and with four, each with its own window and context. */
#include <windows.h>
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_WINDOWS 256
#define CALLS 5000
#define FRAMES 60

static HDC dcs[4];
static HWND top, stays[4], windows[MAX_WINDOWS];
static HANDLE request, done;
static LARGE_INTEGER frequency;

static void pump( DWORD ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;
    do
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        Sleep( 5 );
    } while ((int)(end - GetTickCount()) > 0);
}

static void fail( const char *what )
{
    printf( "INVALID %s failed, error %lu\n", what, GetLastError() );
    fflush( stdout );
    ExitProcess( 2 );
}

static int handles(void)
{
    int count = 0;
    UINT_PTR value;
    DWORD flags;
    for (value = 4; value < 0x20000; value += 4) count += !!GetHandleInformation( (HANDLE)value, &flags );
    return count;
}

static double now(void)
{
    LARGE_INTEGER counter;
    QueryPerformanceCounter( &counter );
    return counter.QuadPart * 1e6 / frequency.QuadPart;
}

static HDC get_dc( HWND hwnd )
{
    PIXELFORMATDESCRIPTOR pfd = { sizeof(pfd), 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 24 };
    HDC dc = GetDC( hwnd );
    if (!dc || !SetPixelFormat( dc, ChoosePixelFormat( dc, &pfd ), &pfd )) fail( "SetPixelFormat" );
    return dc;
}

static void frame( HDC dc )
{
    glClearColor( 0, .5, 0, 1 );
    glClear( GL_COLOR_BUFFER_BIT );
    if (!SwapBuffers( dc )) fail( "SwapBuffers" );
}

static double viewport[4], frames[4];
static HANDLE start_event;

static DWORD WINAPI cost( void *arg )
{
    int i, n = (int)(INT_PTR)arg;
    HDC dc = dcs[n];
    HGLRC ctx = wglCreateContext( dc );
    double start;

    if (!ctx || !wglMakeCurrent( dc, ctx )) fail( "wglMakeCurrent" );
    for (i = 0; i < 3; i++) frame( dc );
    if (WaitForSingleObject( start_event, 20000 )) fail( "wait" );
    start = now();
    for (i = 0; i < CALLS; i++) glViewport( 0, 0, 100, 100 );
    viewport[n] = (now() - start) / CALLS;
    start = now();
    for (i = 0; i < FRAMES; i++) frame( dc );
    frames[n] = (now() - start) / FRAMES;
    wglMakeCurrent( 0, 0 );
    wglDeleteContext( ctx );
    return 0;
}

static void costs( const char *when, int threads )
{
    HANDLE thread[4];
    int i;

    start_event = CreateEventA( 0, TRUE, FALSE, 0 );
    for (i = 0; i < threads; i++) thread[i] = CreateThread( 0, 0, cost, (void *)(INT_PTR)i, 0, 0 );
    Sleep( 500 );
    SetEvent( start_event );
    if (WaitForMultipleObjects( threads, thread, TRUE, 30000 ) >= threads) fail( "threads" );
    printf( "%s, %d thread(s):", when, threads );
    for (i = 0; i < threads; i++) printf( "  viewport %.1f us, frame %.0f us", viewport[i], frames[i] );
    printf( "\n" );
    fflush( stdout );
}

static int child( int count )
{
    HWND own = CreateWindowA( "batch_test", "", WS_POPUP | WS_VISIBLE, 700, 0, 100, 100, 0, 0, 0, 0 );
    HDC dc = dcs[0] = get_dc( stays[0] ), other;
    HGLRC ctx = wglCreateContext( dc );
    double start;
    int i, base;

    for (i = 1; i < 4; i++) dcs[i] = get_dc( stays[i] );
    if (!ctx || !wglMakeCurrent( dc, ctx )) fail( "wglMakeCurrent" );
    printf( "renderer %s, %d windows\n", (const char *)glGetString( GL_RENDERER ), count );
    for (i = 0; i < 3; i++) frame( dc );
    base = handles();
    for (i = 0; i < count; i++)
    {
        other = get_dc( windows[i] );
        if (!wglMakeCurrent( other, ctx )) fail( "wglMakeCurrent" );
        frame( other );
    }
    if (!wglMakeCurrent( dc, ctx )) fail( "wglMakeCurrent" );
    frame( dc );
    printf( "handles: before 0, drawn %d", handles() - base );
    start = now();
    for (i = 0; i < 200; i++) if (!wglMakeCurrent( 0, 0 ) || !wglMakeCurrent( dc, ctx )) fail( "wglMakeCurrent" );
    printf( ", switching %.1f us", (now() - start) / 400 );
    SetEvent( request );
    if (WaitForSingleObject( done, 10000 )) fail( "wait" );
    for (i = 0; i < count; i++) if (IsWindow( windows[i] )) fail( "DestroyWindow" );
    printf( ", windows destroyed %d", handles() - base );
    Sleep( 1000 );
    printf( ", a second later %d", handles() - base );
    frame( dc );
    printf( ", after one more frame %d\n", handles() - base );
    fflush( stdout );
    wglMakeCurrent( 0, 0 );
    wglDeleteContext( ctx );

    costs( "windows of another process", 1 );
    costs( "windows of another process", 4 );
    dcs[0] = get_dc( own );
    costs( "window of this process", 1 );
    return 0;
}

int main( int argc, char **argv )
{
    WNDCLASSA cls = { CS_OWNDC, DefWindowProcA, 0, 0, GetModuleHandleA( 0 ), 0, 0, 0, 0, "batch_test" };
    int i, count = argc > 1 ? atoi( argv[argc - 1] ) : 32;
    char command[MAX_PATH + 60], path[MAX_PATH];
    STARTUPINFOA si = { sizeof(si) };
    PROCESS_INFORMATION pi;
    HWND hwnd;
    DWORD ret;

    if (count < 1 || count > MAX_WINDOWS) return 1;
    QueryPerformanceFrequency( &frequency );
    RegisterClassA( &cls );
    if (argc > 3)
    {
        top = (HWND)(ULONG_PTR)strtoul( argv[2], 0, 16 );
        request = OpenEventA( EVENT_ALL_ACCESS, 0, "batch_request" );
        done = OpenEventA( EVENT_ALL_ACCESS, 0, "batch_done" );
        for (i = 0; i < count + 4; i++)
        {
            if (!(hwnd = GetDlgItem( top, 1 + i ))) fail( "GetDlgItem" );
            if (i < 4) stays[i] = hwnd; else windows[i - 4] = hwnd;
        }
        return child( count );
    }
    request = CreateEventA( 0, 0, 0, "batch_request" );
    done = CreateEventA( 0, 0, 0, "batch_done" );
    top = CreateWindowA( "batch_test", "batch", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE, 20, 20, 660, 600, 0, 0, 0, 0 );
    for (i = 0; i < count + 4; i++)
        CreateWindowA( "batch_test", "", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, i % 20 * 32, i / 20 * 32, 30, 30, top, (HMENU)(INT_PTR)(1 + i), 0, 0 );
    pump( 500 );
    GetModuleFileNameA( 0, path, MAX_PATH );
    sprintf( command, "\"%s\" child %lx %d", path, (ULONG)(ULONG_PTR)top, count );
    if (!CreateProcessA( 0, command, 0, 0, TRUE, 0, 0, 0, &si, &pi )) fail( "CreateProcess" );
    while (WaitForSingleObject( pi.hProcess, 0 ))
    {
        if (!WaitForSingleObject( request, 0 ))
        {
            for (i = 0; i < count; i++) DestroyWindow( GetDlgItem( top, 5 + i ) );
            SetEvent( done );
        }
        pump( 5 );
    }
    GetExitCodeProcess( pi.hProcess, &ret );
    return ret;
}
