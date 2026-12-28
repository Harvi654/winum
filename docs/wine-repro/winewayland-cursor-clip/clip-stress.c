/* Changes the shape of a layered window in one thread and the clip rectangle and the mouse position in another one. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   clip-stress.exe [SECONDS]
 *
 * Both reach the constraint of the pointer in winewayland, one with the lock of the window surface held. Prints how many rounds each did, "stuck" and exit code 1 if one stands still for 5 seconds. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

static HWND hwnd;
static volatile LONG shapes, clips, stop;

static DWORD CALLBACK shape_thread( void *arg )
{
    int w = GetSystemMetrics( SM_CXSCREEN ), h = GetSystemMetrics( SM_CYSCREEN ), x, y;
    BITMAPINFO info = { { sizeof(info.bmiHeader), w, -h, 1, 32, BI_RGB } };
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    POINT zero = { 0, 0 };
    SIZE size = { w, h };
    HDC dc = CreateCompatibleDC( NULL );
    DWORD *bits;

    SelectObject( dc, CreateDIBSection( dc, &info, DIB_RGB_COLORS, (void **)&bits, NULL, 0 ) );
    while (!stop)
    {
        int full = shapes % 3 == 0, left = (shapes * 37) % (w / 2);
        for (y = 0; y < h; y++) for (x = 0; x < w; x++) bits[y * w + x] = full || (x >= left && x < left + 200 && y < h / 2) ? 0xffc08000 : 0;
        UpdateLayeredWindow( hwnd, NULL, &zero, &size, dc, &zero, 0, &blend, ULW_ALPHA );
        InterlockedIncrement( &shapes );
    }
    return 0;
}

static DWORD CALLBACK watch_thread( void *arg )
{
    LONG old_shapes = -1, old_clips = -1;
    while (!stop)
    {
        if (old_shapes == shapes || old_clips == clips)
        {
            printf( "stuck: shapes %ld, clips %ld\n", shapes, clips );
            fflush( stdout );
            ExitProcess( 1 );
        }
        old_shapes = shapes;
        old_clips = clips;
        Sleep( 5000 );
    }
    return 0;
}

int main( int argc, char **argv )
{
    DWORD end = GetTickCount() + 1000 * (argc > 1 ? atoi( argv[1] ) : 20);
    WNDCLASSW cls = { 0 };
    HANDLE thread;
    MSG msg;

    cls.lpfnWndProc = DefWindowProcW;
    cls.hCursor = LoadCursorW( NULL, (const WCHAR *)IDC_ARROW );
    cls.lpszClassName = L"clip stress";
    RegisterClassW( &cls );
    hwnd = CreateWindowExW( WS_EX_LAYERED, cls.lpszClassName, L"stress", WS_POPUP, 0, 0, GetSystemMetrics( SM_CXSCREEN ), GetSystemMetrics( SM_CYSCREEN ), NULL, NULL, NULL, NULL );
    ShowWindow( hwnd, SW_SHOW );
    SetForegroundWindow( hwnd );
    thread = CreateThread( NULL, 0, shape_thread, NULL, 0, NULL );
    CreateThread( NULL, 0, watch_thread, NULL, 0, NULL );
    while ((int)(end - GetTickCount()) > 0)
    {
        RECT rect = { clips % 50, clips % 30, 300 + clips % 400, 300 + clips % 200 };
        ClipCursor( clips % 4 ? &rect : NULL );
        if (clips % 5 == 0) SetCursorPos( 100 + clips % 200, 100 + clips % 100 );
        if (clips % 40 == 0) ShowCursor( FALSE );
        if (clips % 40 == 20) ShowCursor( TRUE );
        while (PeekMessageW( &msg, NULL, 0, 0, PM_REMOVE )) DispatchMessageW( &msg );
        Sleep( 1 );
        InterlockedIncrement( &clips );
    }
    stop = 1;
    WaitForSingleObject( thread, 10000 );
    ClipCursor( NULL );
    printf( "done: shapes %ld, clips %ld, foreground %d\n", shapes, clips, GetForegroundWindow() == hwnd );
    return 0;
}
