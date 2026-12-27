/* A program with known pauses, for timeline.c. AI-assisted (Claude), LGPL-2.1-or-later.
 * A thread moves the mouse every 10 ms for 8 s. On each move the main thread sets 100 properties of its window (requests). On each
 * 20th it also sleeps for 80 ms, on each 20th plus 10 it computes for 80 ms, on each 20th plus 5 it waits 80 ms for another thread that has a critical section. */
#include <windows.h>
#include <stdio.h>

static HWND win;
static CRITICAL_SECTION lock;
static HANDLE take;
static int moves;

static DWORD WINAPI holder( void *arg )
{
    for (;;)
    {
        WaitForSingleObject( take, INFINITE );
        EnterCriticalSection( &lock );
        Sleep( 90 );
        LeaveCriticalSection( &lock );
    }
}

static DWORD WINAPI mover( void *arg )
{
    INPUT input = { INPUT_MOUSE };
    int i;
    Sleep( 1000 );
    input.mi.dwFlags = MOUSEEVENTF_MOVE;
    for (i = 0; i < 800; i++)
    {
        input.mi.dx = i / 50 % 2 ? 2 : -2;
        SendInput( 1, &input, sizeof(input) );
        Sleep( 10 );
    }
    PostMessageA( win, WM_CLOSE, 0, 0 );
    return 0;
}

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    LARGE_INTEGER start, end, frequency;
    char name[80];
    int i;

    if (msg == WM_DESTROY) PostQuitMessage( 0 );
    if (msg != WM_MOUSEMOVE) return DefWindowProcA( hwnd, msg, wp, lp );
    moves++;
    for (i = 0; i < 100; i++) { sprintf( name, "p%d", i ); SetPropA( hwnd, name, (HANDLE)1 ); }
    if (moves % 20 == 0) Sleep( 80 );
    if (moves % 20 == 5)
    {
        SetEvent( take );
        Sleep( 10 );
        EnterCriticalSection( &lock );
        LeaveCriticalSection( &lock );
    }
    if (moves % 20 == 10)
    {
        QueryPerformanceFrequency( &frequency );
        QueryPerformanceCounter( &start );
        do QueryPerformanceCounter( &end ); while ((end.QuadPart - start.QuadPart) * 1000 < 80 * frequency.QuadPart);
    }
    return 0;
}

int main(void)
{
    WNDCLASSA cls = { 0, proc, 0, 0, GetModuleHandleA( 0 ), 0, LoadCursorA( 0, (LPCSTR)IDC_ARROW ), 0, 0, "timeline_test" };
    MSG msg;

    InitializeCriticalSection( &lock );
    take = CreateEventA( 0, 0, 0, 0 );
    RegisterClassA( &cls );
    win = CreateWindowA( "timeline_test", "", WS_POPUP | WS_VISIBLE, 0, 0, 600, 500, 0, 0, 0, 0 );
    SetCursorPos( 300, 250 );
    CloseHandle( CreateThread( 0, 0, holder, 0, 0, 0 ) );
    CloseHandle( CreateThread( 0, 0, mover, 0, 0, 0 ) );
    while (GetMessageA( &msg, 0, 0, 0 ) > 0) DispatchMessageA( &msg );
    printf( "moves=%d\n", moves );
    return 0;
}
