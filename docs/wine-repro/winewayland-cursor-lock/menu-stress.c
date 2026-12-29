/* Opens and closes a menu like Inventor's again and again: a layered window of the size of the screen, drawn in parts. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   menu-stress.exe [SECONDS] [destroy|hide|region]
 *
 * region: destroy, and the window gets another region before each picture.
 * menu-stress.py moves the mouse meanwhile, so that the compositor tells about the pointer in a new window while that window is drawn or destroyed.
 * Prints the number of rounds, or "STUCK" and exit code 1 if no round ends for 5 seconds. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static volatile LONG rounds, stop;

static DWORD CALLBACK watch_thread( void *arg )
{
    LONG old = -1;
    while (!stop)
    {
        if (old == rounds)
        {
            printf( "STUCK after %ld rounds\n", rounds );
            fflush( stdout );
            if (getenv( "STAY" )) Sleep( INFINITE );    /* for hang-report.py */
            TerminateProcess( GetCurrentProcess(), 1 );
        }
        old = rounds;
        Sleep( 5000 );
    }
    return 0;
}

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam )
{
    static const WCHAR *cursors[] = { (const WCHAR *)IDC_ARROW, (const WCHAR *)IDC_HAND, (const WCHAR *)IDC_CROSS };
    static int n;
    if (msg == WM_MOUSEMOVE) SetCursor( LoadCursorW( NULL, cursors[++n % 3] ) );
    if (msg == WM_SETCURSOR) return TRUE;
    return DefWindowProcW( hwnd, msg, wparam, lparam );
}

static void pump( DWORD ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;
    do
    {
        while (PeekMessageW( &msg, NULL, 0, 0, PM_REMOVE )) DispatchMessageW( &msg );
        MsgWaitForMultipleObjects( 0, NULL, FALSE, 2, QS_ALLINPUT );
    } while ((int)(end - GetTickCount()) > 0);
}

int main( int argc, char **argv )
{
    int width = GetSystemMetrics( SM_CXSCREEN ), height = GetSystemMetrics( SM_CYSCREEN ), x, y, part;
    DWORD end = GetTickCount() + 1000 * (argc > 1 ? atoi( argv[1] ) : 20);
    BITMAPINFO info = { { sizeof(info.bmiHeader), width, -height, 1, 32, BI_RGB } };
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    BOOL hide = argc > 2 && !strcmp( argv[2], "hide" ), region = argc > 2 && !strcmp( argv[2], "region" );
    SIZE size = { width, height };
    HWND below, hwnd = NULL;
    POINT zero = { 0, 0 };
    WNDCLASSW cls = { 0 };
    DWORD *bits;
    HDC dc;

    cls.lpfnWndProc = proc;
    cls.hbrBackground = CreateSolidBrush( RGB( 0, 0, 200 ) );
    cls.lpszClassName = L"menu stress";
    RegisterClassW( &cls );
    below = CreateWindowExW( 0, cls.lpszClassName, L"below", WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_MAXIMIZE, 0, 0, 600, 400, NULL, NULL, NULL, NULL );
    pump( 500 );
    dc = CreateCompatibleDC( NULL );
    SelectObject( dc, CreateDIBSection( dc, &info, DIB_RGB_COLORS, (void **)&bits, NULL, 0 ) );
    CreateThread( NULL, 0, watch_thread, NULL, 0, NULL );

    while ((int)(end - GetTickCount()) > 0)
    {
        if (!hwnd) hwnd = CreateWindowExW( WS_EX_LAYERED, cls.lpszClassName, L"menu", WS_POPUP, 0, 0, width, height, below, NULL, NULL, NULL );
        for (part = 0; part < 4; part++)
        {
            int left = width / 2 - 150 + 40 * ((rounds + part) % 5);
            memset( bits, 0, width * height * 4 );
            for (y = height / 2 - 150; y < height / 2 + 150; y++)
                for (x = left; x < left + 200; x++) bits[y * width + x] = 0xffc08000;
            UpdateLayeredWindow( hwnd, NULL, &zero, &size, dc, &zero, 0, &blend, ULW_ALPHA );
            if (region) SetWindowRgn( hwnd, CreateRectRgn( part, part, width, height ), TRUE );
            if (!part)
            {
                ShowWindow( hwnd, SW_SHOW );
                SetForegroundWindow( hwnd );
            }
            pump( 12 );
        }
        if (hide) ShowWindow( hwnd, SW_HIDE );
        else
        {
            DestroyWindow( hwnd );
            hwnd = NULL;
        }
        pump( 5 );
        InterlockedIncrement( &rounds );
    }
    stop = 1;
    printf( "done: %ld rounds\n", rounds );
    return 0;
}
