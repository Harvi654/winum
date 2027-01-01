/* One thread changes the display mode, another one draws into the same window and flushes it.
 * mode-flush.exe [SECONDS]. Prints DONE at its end. With the fault the process ends before.
 * Wine draws a window through a surface of its own size then, and each mode has another one behind it.
 * Original AI-assisted (Claude), LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

static HWND window;
static volatile LONG stop, drawn;

static DWORD WINAPI draw( void *arg )
{
    while (!stop)
    {
        HDC dc = GetDC( window );
        RECT r = {0, 0, 640, 480};
        HBRUSH brush = CreateSolidBrush( RGB( drawn & 255, 128, 0 ));
        FillRect( dc, &r, brush );
        DeleteObject( brush );
        ReleaseDC( window, dc );
        /* Wine flushes all windows of the process when a thread waits for messages */
        MsgWaitForMultipleObjects( 0, NULL, FALSE, 1, QS_ALLINPUT );
        InterlockedIncrement( &drawn );
    }
    return 0;
}

int main( int argc, char **argv )
{
    static const int modes[][2] = {{640, 480}, {800, 600}, {1024, 768}};
    DWORD end = GetTickCount() + 1000 * (argc > 1 ? atoi( argv[1] ) : 15);
    DEVMODEA mode = {.dmSize = sizeof(mode), .dmFields = DM_PELSWIDTH | DM_PELSHEIGHT};
    unsigned int i, changes = 0, failed = 0;
    HANDLE threads[2];
    MSG msg;

    setvbuf( stdout, NULL, _IONBF, 0 );
    window = CreateWindowA( "static", "mode-flush", WS_POPUP | WS_VISIBLE, 0, 0, 640, 480, 0, 0, 0, 0 );
    for (i = 0; i < 2; i++) threads[i] = CreateThread( NULL, 0, draw, NULL, 0, NULL );
    for (i = 0; (int)(end - GetTickCount()) > 0; i++)
    {
        mode.dmPelsWidth = modes[i % 3][0];
        mode.dmPelsHeight = modes[i % 3][1];
        if (ChangeDisplaySettingsA( &mode, CDS_FULLSCREEN )) failed++; else changes++;
        SetWindowPos( window, 0, 0, 0, 640, 480, SWP_NOZORDER | SWP_FRAMECHANGED );
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
    }
    stop = 1;
    WaitForMultipleObjects( 2, threads, TRUE, 5000 );
    ChangeDisplaySettingsA( NULL, 0 );
    printf( "DONE changes=%u failed=%u drawn=%ld\n", changes, failed, drawn );
    return 0;
}
