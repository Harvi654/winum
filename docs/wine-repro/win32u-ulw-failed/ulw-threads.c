/* Several threads update one layered window with changing sizes. ulw-threads.exe [SECONDS] [THREADS]
 *
 * Prints how often UpdateLayeredWindow() failed, or "STUCK" if a thread doesn't end. The first thread, if there are more, uses SetWindowPos(): then
 * Wine copies the picture to the new surface. In Wine, run it with WINEDEBUG=warn+bitmap and count "already selected in another DC": each one is
 * a bitmap that wasn't drawn to. AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

static HWND window;
static volatile LONG calls, failed, stop;
static int count;

static BOOL update( HDC hdc, int width, int height )
{
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    SIZE size = {width, height};
    POINT zero = {0, 0};
    return UpdateLayeredWindow( window, 0, NULL, &size, hdc, &zero, 0, &blend, ULW_ALPHA );
}

static HDC create_source(void)
{
    BITMAPINFO info = {{sizeof(info.bmiHeader), 400, -400, 1, 32, BI_RGB}};
    HDC hdc = CreateCompatibleDC( 0 );
    DWORD *bits;
    int i;
    SelectObject( hdc, CreateDIBSection( 0, &info, DIB_RGB_COLORS, (void **)&bits, NULL, 0 ) );
    for (i = 0; i < 400 * 400; i++) bits[i] = 0xff00c800;
    return hdc;
}

static DWORD CALLBACK update_thread( void *arg )
{
    HDC hdc = create_source();
    unsigned int i = 7 * (DWORD_PTR)arg;
    while (!stop)
    {
        i++;
        /* a surface grows in steps of 128, so these need another one */
        if (count > 1 && !arg) SetWindowPos( window, 0, 0, 0, 100 + i % 3 * 130, 100 + i % 2 * 130, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
        else if (!update( hdc, 100 + i % 3 * 130, 100 + i % 2 * 130 )) InterlockedIncrement( &failed );
        InterlockedIncrement( &calls );
    }
    return 0;
}

int main( int argc, char **argv )
{
    DWORD start = GetTickCount(), seconds = argc > 1 ? atoi( argv[1] ) : 10;
    int i;
    HANDLE threads[16];
    MSG msg;

    count = argc > 2 ? atoi( argv[2] ) : 3;
    if (count > 16) count = 16;
    window = CreateWindowExA( WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW, "static", "ulw-threads", WS_POPUP, 100, 100, 100, 100, 0, 0, 0, 0 );
    ShowWindow( window, SW_SHOWNA );
    for (i = 0; i < count; i++) threads[i] = CreateThread( NULL, 0, update_thread, (void *)(DWORD_PTR)i, 0, NULL );
    while (GetTickCount() - start < seconds * 1000)
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        Sleep( 1 );
    }
    stop = 1;
    /* they send messages to this one */
    for (i = 0; i < 500 && WaitForMultipleObjects( count, threads, TRUE, 10 ) == WAIT_TIMEOUT; i++)
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
    for (i = 0; i < count; i++) if (WaitForSingleObject( threads[i], 0 )) { printf( "STUCK thread %d after %ld calls\n", i, calls ); fflush( stdout ); if (getenv( "STAY" )) Sleep( INFINITE ); return 2; }
    printf( "%ld calls, %ld failed\n", calls, failed );
    return !calls ? 3 : failed ? 1 : 0;
}
