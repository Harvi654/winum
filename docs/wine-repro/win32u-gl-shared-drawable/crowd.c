/* Several threads of a process draw into the same window of another one. Does one that waits for an image go on when the others give theirs back?
 *   crowd.exe own|bare THREADS [resize] [nested] [cross] [FILE]
 * own: each thread has its own context in the same window. bare: only the first has one, the others call SwapBuffers() without.
 * First they draw in turn, then all at once.
 * Without FILE: 60 frames each, at once. Nothing fails on purpose.
 * With FILE, for a test build that looks there (../win32u-gl-import-failed): each of them draws one frame, holds its image for 400 ms, and then the
 * image can't be imported, so it goes back. With four threads the fourth one waits for an image meanwhile (R188).
 * resize: for five seconds, and the window changes its size every 30 ms and is minimized now and then (R195).
 * nested: the window answers slowly, and a message comes for the first thread meanwhile, whose handler calls SwapBuffers() too (R197).
 * cross: as nested, but that handler sends a message to the second thread, which draws too, and looks at its messages after each frame.
 * Counted apart: threads that come back, calls that succeed, handles that are left. What the pictures look like isn't measured.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX 8
static HWND window;
static HANDLE turn[MAX], ready, go;
static volatile LONG done, drew, refused;
static LONG took[MAX];
static const char *file_name;
static int frames = 60;
static BOOL bare, resize, nested, cross, swapping;
static volatile LONG inner, warm_refused, stop, calls;
static HWND helper, second;
static HDC helper_dc;

static LRESULT CALLBACK helper_proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    static int depth;

    if (msg == WM_USER && swapping && !depth)
    {
        depth++;
        InterlockedIncrement( &inner );
        if (!cross) SwapBuffers( helper_dc );
        else SendMessageA( second, WM_NULL, 0, 0 );
        depth--;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

static DWORD WINAPI sender( void *arg )
{
    DWORD_PTR result;
    while (!stop)
    {
        SendMessageTimeoutA( helper, WM_USER, 0, 0, SMTO_NORMAL, 200, &result );
        Sleep( 5 );
    }
    return 0;
}

static void who_fails( const char *side )
{
    FILE *file = fopen( file_name, "w" );
    if (!file) ExitProcess( 2 );
    fputs( side, file );
    fclose( file );
}

static DWORD WINAPI drawer( void *arg )
{
    PIXELFORMATDESCRIPTOR pfd = { sizeof(pfd), 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 24 };
    int number = (INT_PTR)arg, i;
    MSG msg;
    HDC dc = GetDC( window );
    DWORD start;
    HGLRC ctx;

    WaitForSingleObject( turn[number], INFINITE );
    if (!(bare && number) && (!SetPixelFormat( dc, ChoosePixelFormat( dc, &pfd ), &pfd ) || !(ctx = wglCreateContext( dc )) || !wglMakeCurrent( dc, ctx )))
    {
        printf( "INVALID thread %d has no context, error %lu\n", number, GetLastError() );
        ExitProcess( 2 );
    }
    for (i = 0; i < 2; i++)
    {
        if (!bare || !number) { glClearColor( 0, 1, 0, 1 ); glClear( GL_COLOR_BUFFER_BIT ); }
        if (!SwapBuffers( dc )) InterlockedIncrement( &warm_refused );
    }
    if (nested && !number)
    {
        WNDCLASSA class = {.lpfnWndProc = helper_proc, .lpszClassName = "helper"};
        RegisterClassA( &class );
        helper_dc = dc;
        helper = CreateWindowA( "helper", "", 0, 0, 0, 0, 0, HWND_MESSAGE, 0, 0, 0 );
    }
    if (cross && number == 1) second = CreateWindowA( "static", "", 0, 0, 0, 0, 0, HWND_MESSAGE, 0, 0, 0 );
    SetEvent( ready );
    WaitForSingleObject( go, INFINITE );
    for (i = 0; resize ? !stop : i < frames; i++)
    {
        start = GetTickCount();
        if (!bare || !number) { glClearColor( 0, 0, 1, 1 ); glClear( GL_COLOR_BUFFER_BIT ); }
        InterlockedIncrement( &calls );
        if (!number) swapping = TRUE;
        InterlockedIncrement( SwapBuffers( dc ) ? &drew : &refused );
        if (!number) swapping = FALSE;
        if (cross) while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        start = GetTickCount() - start;
        if (start > took[number]) took[number] = start;
    }
    InterlockedIncrement( &done );
    while (cross) { GetMessageA( &msg, 0, 0, 0 ); DispatchMessageA( &msg ); }
    if (!number && file_name)
    {
        /* later the first one draws a good frame, which the host gives back */
        WaitForSingleObject( turn[0], INFINITE );
        SwapBuffers( dc );
        SetEvent( ready );
    }
    Sleep( INFINITE );
    return 0;
}

static int produce( int count )
{
    DWORD handles[2];
    int i, first;

    ready = CreateEventA( NULL, FALSE, FALSE, NULL );
    go = CreateEventA( NULL, TRUE, FALSE, NULL );
    for (i = 0; i < count; i++)
    {
        turn[i] = CreateEventA( NULL, FALSE, FALSE, NULL );
        CreateThread( NULL, 0, drawer, (void *)(INT_PTR)i, 0, NULL );
        SetEvent( turn[i] );
        if (WaitForSingleObject( ready, 10000 )) { printf( "INVALID thread %d doesn't draw\n", i ); ExitProcess( 2 ); }
    }
    Sleep( 300 );
    if (file_name)
    {
        frames = 1;
        who_fails( "producer-slow" );
    }
    GetProcessHandleCount( GetCurrentProcess(), &handles[0] );
    SetEvent( go );
    if (nested) CreateThread( NULL, 0, sender, NULL, 0, NULL );
    if (resize)
    {
        Sleep( 5000 );
        stop = TRUE;
    }
    for (i = 0; i < (file_name ? 30 : 100) && done < count; i++) Sleep( 100 );
    first = done;
    stop = TRUE;
    Sleep( 300 );
    GetProcessHandleCount( GetCurrentProcess(), &handles[1] );
    printf( "%d of %d threads are back after %d ms, drew %ld refused %ld\n", first, count, i * 100, drew, refused );
    if (file_name) who_fails( "none" );
    if (file_name && first < count)
    {
        SetEvent( turn[0] );
        WaitForSingleObject( ready, 3000 );
        Sleep( 500 );
        printf( "%ld of %d after another frame of the first one\n", done, count );
    }
    for (i = 0; i < count; i++) printf( "%sthread %d %ld ms", i ? ", " : "the longest frame: ", i, took[i] );
    printf( "\nthreads_completed=%d/%d swap_calls=%ld swap_success=%ld swap_failed=%ld warm_up_failed=%ld inner_calls=%ld handles=%lu->%lu\n",
            first, count, calls, drew, refused, warm_refused, inner, handles[0], handles[1] );
    printf( "liveness=%s swap_result=%s image_verified=NOT_MEASURED\n", first == count ? "PASS" : "FAIL",
            calls && drew == calls && !warm_refused ? "PASS" : "FAIL" );
    if (nested && !inner) printf( "INVALID no call came while another one waited\n" );
    fflush( stdout );
    ExitProcess( first != count || drew != calls || warm_refused || (nested && !inner) );
}

int main( int argc, char **argv )
{
    PROCESS_INFORMATION info;
    STARTUPINFOA startup = { sizeof(startup) };
    char command[MAX_PATH * 2];
    DWORD code, size = 0, first = 3;
    MSG msg;
    UINT_PTR timer = 0;

    if (argc > 4 && !strcmp( argv[1], "produce" ))
    {
        window = (HWND)(UINT_PTR)strtoul( argv[2], NULL, 16 );
        bare = !strcmp( argv[3], "bare" );
        resize = !!strstr( GetCommandLineA(), " resize" );
        cross = !!strstr( GetCommandLineA(), " cross" );
        nested = cross || strstr( GetCommandLineA(), " nested" );
        file_name = argc > 5 + resize + nested ? argv[5 + resize + nested] : NULL;
        return produce( atoi( argv[4] ) );
    }
    if (argc < 3 || atoi( argv[2] ) < 1 || atoi( argv[2] ) > MAX) return 2;
    resize = !!strstr( GetCommandLineA(), " resize" );
    cross = !!strstr( GetCommandLineA(), " cross" );
    nested = cross || strstr( GetCommandLineA(), " nested" );
    first += resize + nested;
    window = CreateWindowA( "static", "crowd", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 50, 50, 400, 300, 0, 0, 0, 0 );
    sprintf( command, "%s produce %lx %s %s%s%s %s", argv[0], (unsigned long)(UINT_PTR)window, argv[1], argv[2],
             resize ? " resize" : "", cross ? " cross" : nested ? " nested" : "", argc > first ? argv[first] : "" );
    if (!CreateProcessA( NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &startup, &info )) return 2;
    if (resize) timer = SetTimer( NULL, 0, 30, NULL );
    while (MsgWaitForMultipleObjects( 1, &info.hProcess, FALSE, 30000, QS_ALLINPUT ) == 1)
    {
        if (nested) Sleep( 20 );
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE ))
        {
            if (!timer || msg.message != WM_TIMER || msg.wParam != timer) { DispatchMessageA( &msg ); continue; }
            size++;
            if (size % 40 == 20) ShowWindow( window, SW_MINIMIZE );
            else if (size % 40 == 25) ShowWindow( window, SW_RESTORE );
            else if (size % 40 < 20 || size % 40 > 25)
                SetWindowPos( window, 0, 0, 0, 300 + size * 37 % 400, 250 + size * 23 % 300, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
        }
    }
    if (!GetExitCodeProcess( info.hProcess, &code ) || code == STILL_ACTIVE) { TerminateProcess( info.hProcess, 3 ); return 3; }
    return code;
}
