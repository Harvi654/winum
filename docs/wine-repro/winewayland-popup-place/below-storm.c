/* A small window lies on another one, which another thread changes all the time. For R126. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   python3 popup-place.py wine below-storm.exe [SECONDS [ROUNDS]]     ends by itself
 *
 * The small window (red, 20x20 at 1000,740) has an owner that is never shown, so the driver looks for the window below it. That one is hidden,
 * shown, made a part of main, set free again and destroyed meanwhile. After each round everything rests, the small window is moved by a point
 * and back, and its place on the screen is looked at. "last" is what the window below was then: 0 hidden, 1 on its own, 2 owned by main, 3 gone.
 * Hidden or gone, the place is up to the compositor if the small window was a window of its own by then. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
static HWND M, H, T; static HWND volatile below;
static volatile LONG stop, changes, last; static int pause_ms;
static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (msg == WM_ERASEBKGND)
    {
        RECT r; HBRUSH brush = CreateSolidBrush( GetWindowLongPtrA( hwnd, GWLP_USERDATA ) );
        GetClientRect( hwnd, &r ); FillRect( (HDC)wp, &r, brush ); DeleteObject( brush );
        return 1;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}
static HWND create( DWORD ex_style, DWORD style, int x, int y, int cx, int cy, HWND owner, COLORREF color, const char *name )
{
    HWND hwnd = CreateWindowExA( ex_style, "below-storm", name, style, x, y, cx, cy, owner, 0, 0, 0 );
    SetWindowLongPtrA( hwnd, GWLP_USERDATA, color );
    return hwnd;
}
static void pump( DWORD ms )
{
    DWORD end = GetTickCount() + ms; MSG msg;
    do { while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg ); if (ms) Sleep( 2 ); } while ((int)(end - GetTickCount()) > 0);
}
static DWORD CALLBACK change( void *arg )
{
    unsigned int seed = (UINT_PTR)arg; const UINT flags = SWP_NOSIZE | SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED;
    while (!stop)
    {
        seed = seed * 1103515245 + 12345;
        if (!below) { below = create( 0, WS_POPUP, 700, 500, 500, 280, 0, RGB(0, 0, 90), "below" ); }
        switch ((seed >> 16) % 5)
        {
        case 0: ShowWindow( below, SW_HIDE ); last = 0; break;
        case 1: case 2: SetWindowLongPtrA( below, GWLP_HWNDPARENT, 0 ); SetWindowPos( below, 0, 0, 0, 0, 0, flags | SWP_SHOWWINDOW ); last = 1; break;
        case 3: SetWindowLongPtrA( below, GWLP_HWNDPARENT, (LONG_PTR)M ); SetWindowPos( below, 0, 0, 0, 0, 0, flags | SWP_SHOWWINDOW ); last = 2; break;
        case 4: DestroyWindow( below ); below = 0; last = 3; break;
        }
        changes++;
        pump( pause_ms );
    }
    while (stop == 1) pump( 10 );
    if (below) DestroyWindow( below );
    below = 0;
    return 0;
}
int main( int argc, char **argv )
{
    int seconds = argc > 1 ? atoi( argv[1] ) : 3, rounds = argc > 2 ? atoi( argv[2] ) : 10, i;
    const UINT stay = SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE; WNDCLASSA class = { 0, proc };
    class.lpszClassName = "below-storm"; class.hCursor = LoadCursorA( 0, (char *)IDC_ARROW ); RegisterClassA( &class );
    M = create( 0, WS_OVERLAPPEDWINDOW, 50, 50, 600, 400, 0, RGB(0, 0, 160), "main" );
    H = create( 0, WS_OVERLAPPEDWINDOW, 0, 0, 300, 200, 0, 0, "hidden" );
    ShowWindow( M, SW_MAXIMIZE ); SetForegroundWindow( M ); pump( 1000 );
    pause_ms = 15;
    for (i = 1; i <= rounds; i++)
    {
        HANDLE thread; DWORD end = GetTickCount() + seconds * 1000; int shows = 0;
        stop = 0; thread = CreateThread( NULL, 0, change, (void *)(INT_PTR)(i * 7919), 0, NULL );
        for (T = 0; !T || (int)(end - GetTickCount()) > 0;)
        {
            if (T) DestroyWindow( T );
            T = create( WS_EX_TOOLWINDOW | WS_EX_TOPMOST, WS_POPUP, 1000, 740, 20, 20, H, RGB(255, 0, 0), "small" );
            ShowWindow( T, SW_SHOWNA ); pump( 10 );
            SetWindowPos( T, 0, 990, 740, 0, 0, stay ); pump( 5 );
            SetWindowPos( T, 0, 1000, 740, 0, 0, stay ); pump( 5 );
            shows++;
        }
        stop = 1; pump( 300 );
        SetWindowPos( T, 0, 999, 740, 0, 0, stay ); SetWindowPos( T, 0, 1000, 740, 0, 0, stay ); pump( 500 );
        printf( "round %d last %ld, shown %d times, %ld changes, visible %d\n", i, last, shows, changes, IsWindowVisible( T ) ); fflush( stdout );
        pump( 700 );
        DestroyWindow( T );
        stop = 2; while (MsgWaitForMultipleObjects( 1, &thread, FALSE, 5000, QS_ALLINPUT ) == WAIT_OBJECT_0 + 1) pump( 0 );
        CloseHandle( thread );
    }
    printf( "END\n" ); fflush( stdout ); pump( 500 );
    return 0;
}
