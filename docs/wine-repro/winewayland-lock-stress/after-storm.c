/* Is a window right after several threads have changed it at the same time?
 *
 * Three threads move, size, cut and restyle one window of the main thread for a second. Then all of them stop, and one last
 * change gives it a known place and size. after-storm.py looks whether the screen has exactly that.
 * The changes wait for the main thread, so there is no queue of old ones left at the end.
 * R100 of the review of step10: the driver asks again for the state of a window as long as it changes.
 *
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

static HWND base, window;
static volatile LONG running, calls;

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_PAINT && hwnd == base)
    {
        static const RECT marker = {0, 0, 16, 16};
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint( hwnd, &ps );
        HBRUSH brush = CreateSolidBrush( RGB(250, 250, 0) );
        FillRect( hdc, &marker, brush );
        DeleteObject( brush );
        EndPaint( hwnd, &ps );
        return 0;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

static void pump( DWORD ms )
{
    DWORD start = GetTickCount();
    MSG msg;
    do
    {
        while (GetTickCount() - start < ms && PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        Sleep( 1 );
    }
    while (GetTickCount() - start < ms);
}

static DWORD CALLBACK storm( void *arg )
{
    const UINT flags = SWP_NOZORDER | SWP_NOACTIVATE;
    int number = (int)(INT_PTR)arg;
    unsigned int seed = number * 7919 + GetTickCount();
    POINT origin = {0, 0};

    ClientToScreen( base, &origin );
    while (running)
    {
        int x, y;
        seed = seed * 1103515245 + 12345;
        x = (seed >> 16) % 150;
        y = (seed >> 8) % 150;
        InterlockedIncrement( &calls );
        if (number == 0) SetWindowPos( window, 0, origin.x + x, origin.y + y, 50 + y, 50 + x, flags );
        else if (number == 1) SetWindowRgn( window, x & 1 ? CreateRectRgn( 0, 0, 20 + x, 20 + y ) : 0, TRUE );
        else ShowWindow( window, x & 1 ? SW_HIDE : SW_SHOWNA );
        Sleep( 1 );
    }
    return 0;
}

static DWORD CALLBACK read_line( void *arg )
{
    char line[16];
    return fgets( line, sizeof(line), stdin ) != NULL;
}

int main( int argc, char **argv )
{
    WNDCLASSA class = {0, proc};
    int i, j, rounds = argc > 1 ? atoi( argv[1] ) : 12;
    HANDLE threads[3], reader;

    class.hInstance = GetModuleHandleA( NULL );
    class.hCursor = LoadCursorA( NULL, (LPCSTR)IDC_ARROW );
    class.hbrBackground = CreateSolidBrush( RGB(120, 120, 120) );
    class.lpszClassName = "after-storm";
    RegisterClassA( &class );
    class.hbrBackground = CreateSolidBrush( RGB(0, 200, 0) );
    class.lpszClassName = "after-storm-window";
    RegisterClassA( &class );
    base = CreateWindowExA( 0, "after-storm", "after-storm", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 60, 60, 520, 420, 0, 0, 0, 0 );
    window = CreateWindowExA( WS_EX_NOACTIVATE, "after-storm-window", "window", WS_POPUP, 200, 200, 100, 100, base, 0, 0, 0 );
    pump( 800 );
    printf( "CASES %d\n", rounds );
    fflush( stdout );
    for (i = 1; i <= rounds; i++)
    {
        POINT place = {20 + i * 9, 30 + i * 5};
        int width = 100 + i * 7, height = 80 + i * 6;
        RECT rect;
        MSG msg;

        calls = 0;
        running = 1;
        for (j = 0; j < 3; j++) threads[j] = CreateThread( NULL, 0, storm, (void *)(INT_PTR)j, 0, NULL );
        pump( 1000 );
        running = 0;
        while (WaitForMultipleObjects( 3, threads, TRUE, 0 ) == WAIT_TIMEOUT) pump( 5 );
        for (j = 0; j < 3; j++) CloseHandle( threads[j] );
        /* everything that the threads have posted comes before this */
        PostMessageA( window, WM_APP, 0, 0 );
        while (GetMessageA( &msg, 0, 0, 0 ) && msg.message != WM_APP) DispatchMessageA( &msg );
        ClientToScreen( base, &place );
        SetWindowRgn( window, 0, TRUE );
        SetWindowPos( window, HWND_TOP, place.x, place.y, width, height, SWP_NOACTIVATE | SWP_SHOWWINDOW );
        InvalidateRect( window, NULL, TRUE );
        pump( 500 );
        GetWindowRect( window, &rect );
        MapWindowPoints( 0, base, (POINT *)&rect, 2 );
        printf( "CASE %d %d %d %d %d after %ld changes, Wine says %s at %ld,%ld %ldx%ld\n", i, 20 + i * 9, 30 + i * 5, width, height, calls,
                IsWindowVisible( window ) ? "visible" : "HIDDEN", rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top );
        fflush( stdout );
        reader = CreateThread( NULL, 0, read_line, NULL, 0, NULL );
        while (WaitForSingleObject( reader, 0 )) pump( 10 );
        CloseHandle( reader );
    }
    return 0;
}
