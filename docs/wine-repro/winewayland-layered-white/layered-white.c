/* Shows and removes a layered window of the size of the screen again and again. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   layered-white.exe MODE ROUNDS [PAUSE]     MODE: update  create, UpdateLayeredWindow(), ShowWindow()
 *                                                   show    create, ShowWindow(), UpdateLayeredWindow()
 *                                                   keep    one window, UpdateLayeredWindow() and show, then hide
 *                                                   grow    one window, small and then in the size of the screen
 *                                                   still   one window of 300x300 that stays, ROUNDS times PAUSE
 *
 * Only 60x60 pixels are drawn, the others are transparent. No white pixel is ever given to Windows. The one behind it is blue. PAUSE in ms after showing and after removing. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int width, height;
static HDC dc;

static void pump( DWORD ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;
    do
    {
        while (PeekMessageW( &msg, NULL, 0, 0, PM_REMOVE )) DispatchMessageW( &msg );
        MsgWaitForMultipleObjects( 0, NULL, FALSE, 5, QS_ALLINPUT );
    } while ((int)(end - GetTickCount()) > 0);
}

static void update( HWND hwnd, int w, int h )
{
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    POINT zero = { 0, 0 };
    SIZE size = { w, h };
    if (!UpdateLayeredWindow( hwnd, NULL, &zero, &size, dc, &zero, 0, &blend, ULW_ALPHA )) printf( "INVALID UpdateLayeredWindow, error %lu\n", GetLastError() );
}

int main( int argc, char **argv )
{
    const char *mode = argc > 1 ? argv[1] : "update";
    int i, x, y, rounds = argc > 2 ? atoi( argv[2] ) : 100, pause = argc > 3 ? atoi( argv[3] ) : 40;
    BITMAPINFO info = { { sizeof(info.bmiHeader), 0, 0, 1, 32, BI_RGB } };
    HWND below, hwnd = NULL;
    WNDCLASSW cls = { 0 };
    DWORD *bits;

    width = GetSystemMetrics( SM_CXSCREEN );
    height = GetSystemMetrics( SM_CYSCREEN );
    cls.lpfnWndProc = DefWindowProcW;
    cls.hbrBackground = CreateSolidBrush( RGB( 0, 0, 200 ) );
    cls.lpszClassName = L"layered white";
    RegisterClassW( &cls );
    below = CreateWindowExW( 0, cls.lpszClassName, L"below", WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_MAXIMIZE, 100, 100, 600, 400, NULL, NULL, NULL, NULL );
    pump( 500 );
    dc = CreateCompatibleDC( NULL );
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    SelectObject( dc, CreateDIBSection( dc, &info, DIB_RGB_COLORS, (void **)&bits, NULL, 0 ) );
    memset( bits, 0, width * height * 4 );
    for (y = 40; y < 100; y++) for (x = 40; x < 100; x++) bits[y * width + x] = 0xffc08000;

    if (!strcmp( mode, "still" ))
    {
        hwnd = CreateWindowExW( WS_EX_LAYERED, cls.lpszClassName, L"layered", WS_POPUP, 0, 0, 300, 300, below, NULL, NULL, NULL );
        update( hwnd, 300, 300 );
        ShowWindow( hwnd, SW_SHOW );
        pump( rounds * pause );
        rounds = 0;
    }
    for (i = 0; i < rounds; i++)
    {
        if (!hwnd) hwnd = CreateWindowExW( WS_EX_LAYERED, cls.lpszClassName, L"layered", WS_POPUP, 0, 0, width, height, below, NULL, NULL, NULL );
        if (!strcmp( mode, "show" )) ShowWindow( hwnd, SW_SHOW );
        if (!strcmp( mode, "grow" ))
        {
            update( hwnd, 200, 200 );
            ShowWindow( hwnd, SW_SHOW );
            pump( pause );
        }
        update( hwnd, width, height );
        ShowWindow( hwnd, SW_SHOW );
        pump( pause );
        if (!strcmp( mode, "keep" )) ShowWindow( hwnd, SW_HIDE );
        else { DestroyWindow( hwnd ); hwnd = NULL; }
        pump( pause );
    }
    printf( "%s: %d rounds\n", mode, rounds );
    return 0;
}
