/* Many things that take the locks of win32u and of the driver, at the same time in one program.
 *
 *   all-stress.exe [SECONDS] [MASK]      MASK chooses the threads, a bit for each, all if not given
 *
 * Each thread has its own windows and one part of the work:
 *   0 windows: creates, shows, hides and destroys windows with an owner of the main thread
 *   1 owner: exchanges the owners of two windows, and makes them a child and a popup again
 *   2 layered: UpdateLayeredWindow() on a window of the main thread, from a bitmap and from the DC of a window
 *   3 size: resizes and moves windows of the main thread, and changes their regions
 *   4 opengl: draws and swaps in a child of a window that is resized, and makes a new one now and then
 *   5 icons: other icons and titles
 *   6 monitors: asks for the monitors, and tells all windows that something has changed
 * The main thread handles the messages, moves its caret and changes the cursor.
 *
 * Prints the rounds of each. "STUCK" and exit code 1 if one of them doesn't go on for 10 seconds. With STAY set the program stays then, for hang-report.py.
 * No Vulkan. Nothing is said about the pictures.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <GL/gl.h>
#include <imm.h>
#include <stdio.h>
#include <stdlib.h>

#define THREADS 7
static const char *names[THREADS + 1] = {"windows", "owner", "layered", "size", "opengl", "icons", "monitors", "main"};
static volatile LONG rounds[THREADS + 1], stop;
static HWND main_window, layered, source, canvas;
static unsigned int mask = ~0u;

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_PAINT)
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint( hwnd, &ps );
        FillRect( hdc, &ps.rcPaint, GetSysColorBrush( COLOR_HIGHLIGHT ) );
        EndPaint( hwnd, &ps );
        return 0;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

static void pump(void)
{
    MSG msg;
    int i;
    for (i = 0; i < 20 && PeekMessageA( &msg, 0, 0, 0, PM_REMOVE ); i++) DispatchMessageA( &msg );
}

static HWND create( DWORD ex_style, DWORD style, int x, int y, int width, int height, HWND parent )
{
    return CreateWindowExA( ex_style, "all-stress", "all-stress", style, x, y, width, height, parent, 0, 0, NULL );
}

static void windows_round( int i )
{
    static const DWORD styles[] = {WS_POPUP, WS_POPUP | WS_CAPTION | WS_SYSMENU, WS_OVERLAPPEDWINDOW, WS_POPUP | WS_THICKFRAME};
    HWND hwnd = create( WS_EX_TOOLWINDOW, styles[i % 4], 100 + i % 300, 100, 120, 80, i % 3 ? main_window : 0 );
    HWND menu = create( WS_EX_TOOLWINDOW | WS_EX_TOPMOST, WS_POPUP, 150 + i % 300, 150, 60, 90, hwnd );

    ShowWindow( hwnd, SW_SHOWNA );
    ShowWindow( menu, SW_SHOWNA );
    pump();
    if (i % 2) ShowWindow( hwnd, SW_HIDE );
    pump();
    DestroyWindow( hwnd );
}

static void owner_round( int i )
{
    static HWND a, b;
    HWND first = i % 2 ? a : b, second = i % 2 ? b : a;

    if (!a)
    {
        a = create( WS_EX_TOOLWINDOW, WS_POPUP | WS_VISIBLE, 500, 100, 100, 100, 0 );
        b = create( WS_EX_TOOLWINDOW, WS_POPUP | WS_VISIBLE, 550, 150, 100, 100, a );
        return;
    }
    SetWindowLongPtrA( first, GWLP_HWNDPARENT, 0 );
    SetWindowLongPtrA( second, GWLP_HWNDPARENT, (LONG_PTR)first );
    SetWindowPos( second, 0, 500 + i % 50, 100, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED );
    pump();
    if (i % 8) return;
    SetWindowLongPtrA( second, GWLP_HWNDPARENT, 0 );
    SetWindowLongA( second, GWL_STYLE, WS_CHILD | WS_VISIBLE );
    SetParent( second, first );
    pump();
    SetParent( second, 0 );
    SetWindowLongA( second, GWL_STYLE, WS_POPUP | WS_VISIBLE );
}

static void layered_round( int i )
{
    static HDC memory;
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 200 + i % 50, 0};
    SIZE size = {80 + i % 3 * 130, 80 + i % 2 * 130};
    POINT zero = {0, 0};
    HDC hdc;

    if (!memory)
    {
        HDC screen = GetDC( 0 );
        memory = CreateCompatibleDC( 0 );
        SelectObject( memory, CreateCompatibleBitmap( screen, 400, 400 ) );
        ReleaseDC( 0, screen );
    }
    if (i % 2) UpdateLayeredWindow( layered, 0, NULL, &size, memory, &zero, 0, &blend, ULW_ALPHA );
    else
    {
        hdc = GetDC( source );
        UpdateLayeredWindow( layered, 0, NULL, &size, hdc, &zero, 0, &blend, ULW_ALPHA );
        ReleaseDC( source, hdc );
    }
    pump();
}

static void size_round( int i )
{
    SetWindowPos( main_window, 0, 50, 50, 500 + i % 7 * 40, 400 + i % 5 * 40, SWP_NOZORDER | SWP_NOACTIVATE | (i % 3 ? SWP_NOMOVE : 0) );
    SetWindowPos( source, 0, 300 + i % 60, 300, 150 + i % 100, 150, SWP_NOZORDER | SWP_NOACTIVATE );
    if (!(i % 4)) SetWindowRgn( layered, i % 8 ? CreateRectRgn( 0, 0, 60, 200 ) : 0, TRUE );
    pump();
    Sleep( 1 );
}

static void opengl_round( int i )
{
    static PIXELFORMATDESCRIPTOR pfd = {sizeof(pfd), 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 24};
    static HWND window;
    static HGLRC context;
    static HDC hdc;

    if (!(i % 50))
    {
        wglMakeCurrent( 0, 0 );
        if (context) wglDeleteContext( context );
        if (window) DestroyWindow( window );
        window = create( 0, WS_CHILD | WS_VISIBLE, 20, 20, 200, 150, canvas );
        hdc = GetDC( window );
        SetPixelFormat( hdc, ChoosePixelFormat( hdc, &pfd ), &pfd );
        context = wglCreateContext( hdc );
        wglMakeCurrent( hdc, context );
    }
    glClearColor( i % 10 / 10.f, 0, 0, 1 );
    glClear( GL_COLOR_BUFFER_BIT );
    SwapBuffers( hdc );
    if (!(i % 5)) SetWindowPos( window, 0, 0, 0, 150 + i % 100, 150, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
    pump();
}

static void icons_round( int i )
{
    char title[32];

    sprintf( title, "all-stress %d", i );
    SendMessageTimeoutA( main_window, WM_SETICON, ICON_BIG, (LPARAM)LoadIconA( 0, (LPCSTR)(i % 2 ? IDI_WARNING : IDI_ERROR) ), SMTO_NORMAL, 2000, NULL );
    SendMessageTimeoutA( main_window, WM_SETTEXT, 0, (LPARAM)title, SMTO_NORMAL, 2000, NULL );
    pump();
}

static BOOL CALLBACK monitor_proc( HMONITOR monitor, HDC hdc, RECT *rect, LPARAM lp )
{
    MONITORINFO info = {sizeof(info)};
    return GetMonitorInfoA( monitor, &info );
}

static void monitors_round( int i )
{
    EnumDisplayMonitors( 0, NULL, monitor_proc, 0 );
    SendNotifyMessageA( main_window, WM_DISPLAYCHANGE, 32, MAKELPARAM( 1280, 800 ) );
    if (!(i % 20)) ChangeDisplaySettingsExA( NULL, NULL, 0, 0, NULL );
    pump();
    Sleep( 5 );
}

static void (*const works[THREADS])( int ) = {windows_round, owner_round, layered_round, size_round, opengl_round, icons_round, monitors_round};

static DWORD CALLBACK work_thread( void *arg )
{
    int number = (int)(INT_PTR)arg, i;
    for (i = 0; !stop; i++)
    {
        works[number]( i );
        rounds[number] = i + 1;
    }
    return 0;
}

static void print_rounds(void)
{
    int i;
    for (i = 0; i <= THREADS; i++) if (mask & 1u << i) printf( "%s %ld  ", names[i], rounds[i] );
    printf( "\n" );
    fflush( stdout );
}

static DWORD CALLBACK watch_thread( void *arg )
{
    LONG old[THREADS + 1];
    int i;

    memset( old, 0xff, sizeof(old) );
    for (;;)
    {
        for (i = 0; i <= THREADS; i++)
        {
            if (mask & 1u << i && old[i] == rounds[i])
            {
                printf( "STUCK %s: ", names[i] );
                print_rounds();
                if (getenv( "STAY" )) Sleep( INFINITE );
                TerminateProcess( GetCurrentProcess(), 1 );
            }
            old[i] = rounds[i];
        }
        Sleep( 10000 );
        if (stop) return 0;
    }
}

int main( int argc, char **argv )
{
    WNDCLASSA class = {0, proc};
    DWORD start = GetTickCount(), seconds = argc > 1 ? atoi( argv[1] ) : 20;
    int i;

    if (argc > 2) mask = strtoul( argv[2], NULL, 0 );
    mask |= 1u << THREADS;
    class.lpszClassName = "all-stress";
    RegisterClassA( &class );
    main_window = create( 0, WS_OVERLAPPEDWINDOW | WS_VISIBLE, 50, 50, 500, 400, 0 );
    canvas = create( 0, WS_CHILD | WS_VISIBLE, 0, 0, 300, 300, main_window );
    source = create( WS_EX_TOOLWINDOW, WS_POPUP | WS_VISIBLE, 300, 300, 150, 150, main_window );
    layered = create( WS_EX_LAYERED | WS_EX_TOOLWINDOW, WS_POPUP, 200, 200, 80, 80, main_window );
    ShowWindow( layered, SW_SHOWNA );
    CreateCaret( main_window, 0, 2, 16 );
    for (i = 0; i < THREADS; i++) if (mask & 1u << i) CreateThread( NULL, 0, work_thread, (void *)(INT_PTR)i, 0, NULL );
    CreateThread( NULL, 0, watch_thread, NULL, 0, NULL );
    for (i = 0; GetTickCount() - start < seconds * 1000; i++)
    {
        HIMC context = ImmGetContext( main_window );
        COMPOSITIONFORM form = {CFS_POINT, {i % 300, i % 200}};

        ImmSetCompositionWindow( context, &form );
        ImmReleaseContext( main_window, context );
        SetCaretPos( i % 300, i % 200 );
        SetCursor( LoadCursorA( 0, (LPCSTR)(i % 2 ? IDC_ARROW : IDC_CROSS) ) );
        pump();
        rounds[THREADS] = i + 1;
        MsgWaitForMultipleObjects( 0, NULL, FALSE, 2, QS_ALLINPUT );
    }
    print_rounds();
    stop = 1;
    /* the threads may be anywhere, there is nothing to clean up */
    TerminateProcess( GetCurrentProcess(), 0 );
    return 0;
}
