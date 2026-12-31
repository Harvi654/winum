/* A layered window is sized while the process has nearly no GDI handles left. Does it keep its picture?
 *
 * layered-no-handles.exe [MS [FIRST LAST]]
 *
 * A blue window is below. For 0 to 8 free handles, or 70000 for all: UpdateLayeredWindow() draws a red window of 200x150, all handles but so many are used up,
 * SetWindowPos() makes it larger, the handles are freed. A corner of 20x20 is drawn again, in green, and that brings the rest of the
 * contents to the screen too. layered-no-handles.py looks at it: red where the picture was, blue in the new part, as nothing was drawn there.
 *
 * x86_64-w64-mingw32-gcc -O2 -Wall -o layered-no-handles.exe layered-no-handles.c -lgdi32
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

static HGDIOBJ used[70000];

static void run( DWORD ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;

    do
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        MsgWaitForMultipleObjects( 0, NULL, FALSE, 10, QS_ALLINPUT );
    } while ((int)(end - GetTickCount()) > 0);
}

static BOOL draw( HWND hwnd, int width, int height, DWORD color, const RECT *dirty )
{
    BITMAPINFO info = {{sizeof(info.bmiHeader), width, -height, 1, 32, BI_RGB}};
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UPDATELAYEREDWINDOWINFO ulw = {sizeof(ulw)};
    HDC hdc = CreateCompatibleDC( 0 );
    SIZE size = {width, height};
    POINT pt = {0, 0};
    HBITMAP bitmap;
    DWORD *bits;
    BOOL ret;
    int i;

    bitmap = CreateDIBSection( 0, &info, DIB_RGB_COLORS, (void **)&bits, 0, 0 );
    for (i = 0; i < width * height; i++) bits[i] = color;
    SelectObject( hdc, bitmap );
    ulw.psize = &size;
    ulw.hdcSrc = hdc;
    ulw.pptSrc = &pt;
    ulw.pblend = &blend;
    ulw.dwFlags = ULW_ALPHA;
    ulw.prcDirty = dirty;
    ret = UpdateLayeredWindowIndirect( hwnd, &ulw );
    DeleteDC( hdc );
    DeleteObject( bitmap );
    return ret;
}

int main( int argc, char **argv )
{
    int ms = argc > 1 ? atoi( argv[1] ) : 500, first = argc > 3 ? atoi( argv[2] ) : 0, last = argc > 3 ? atoi( argv[3] ) : 8;
    int keep, count, i;
    WNDCLASSA class = {0};
    HWND below;

    setvbuf( stdout, NULL, _IONBF, 0 );
    class.lpfnWndProc = DefWindowProcA;
    class.hbrBackground = CreateSolidBrush( RGB(0, 0, 255) );
    class.lpszClassName = "layered-no-handles below";
    RegisterClassA( &class );
    /* nothing draws into the layered window but UpdateLayeredWindow() */
    class.hbrBackground = 0;
    class.lpszClassName = "layered-no-handles";
    RegisterClassA( &class );
    below = CreateWindowA( "layered-no-handles below", "below", WS_POPUP | WS_VISIBLE | WS_MAXIMIZE, 0, 0, GetSystemMetrics( SM_CXSCREEN ),
                           GetSystemMetrics( SM_CYSCREEN ), 0, 0, 0, 0 );
    UpdateWindow( below );
    run( 500 );

    for (keep = first; keep <= last; keep++)
    {
        HWND hwnd = CreateWindowExA( WS_EX_LAYERED | WS_EX_TOOLWINDOW, "layered-no-handles", "layered", WS_POPUP, 100, 100, 200, 150, below, 0, 0, 0 );
        RECT corner = {0, 0, 20, 20};
        BOOL drawn, sized;
        RECT rect;

        drawn = draw( hwnd, 200, 150, 0xffff0000, NULL );
        ShowWindow( hwnd, SW_SHOWNOACTIVATE );
        run( 100 );

        for (count = 0; count < ARRAYSIZE(used); count++) if (!(used[count] = CreateSolidBrush( count + 1 ))) break;
        for (i = 0; i < keep && count; i++) DeleteObject( used[--count] );
        sized = SetWindowPos( hwnd, 0, 0, 0, 300, 250, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
        for (i = 0; i < count; i++) DeleteObject( used[i] );

        run( 200 );
        drawn &= draw( hwnd, 300, 250, 0xff00ff00, &corner );
        run( 100 );
        GetWindowRect( hwnd, &rect );
        printf( "LOOK %d free, drawn %d, sized %d to %ldx%ld\n", keep, drawn, sized, rect.right - rect.left, rect.bottom - rect.top );
        run( ms );
        DestroyWindow( hwnd );
        run( 50 );
    }
    return 0;
}
