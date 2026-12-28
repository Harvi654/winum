/* Changes a layered window in fifteen steps, to compare the picture of two builds. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 * After every step it prints the return value and the rectangle of the window and waits for a line on stdin. layered-steps.py takes a screenshot then. */
#include <windows.h>
#include <stdio.h>

static HWND hwnd;
static HDC dc;
static DWORD *bits;

static void pump( DWORD ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;
    do
    {
        while (PeekMessageW( &msg, NULL, 0, 0, PM_REMOVE )) DispatchMessageW( &msg );
        Sleep( 5 );
    } while ((int)(end - GetTickCount()) > 0);
}

/* a chessboard of the color and nothing */
static void fill( DWORD color )
{
    int i;
    for (i = 0; i < 800 * 600; i++) bits[i] = ((i / 800 / 10 + i % 800 / 10) & 1) ? color : 0;
}

static void step( int n, POINT *pos, int w, int h, RECT *dirty, HDC src, DWORD flags, BYTE alpha )
{
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, alpha, AC_SRC_ALPHA };
    POINT zero = { 0, 0 };
    SIZE size = { w, h };
    UPDATELAYEREDWINDOWINFO info = { sizeof(info), 0, pos, w ? &size : NULL, src, src ? &zero : NULL, 0, &blend, flags, dirty };
    BOOL ret = UpdateLayeredWindowIndirect( hwnd, &info );
    RECT rect;

    GetWindowRect( hwnd, &rect );
    pump( 600 );
    printf( "STEP %d ret %d rect %ld,%ld,%ld,%ld\n", n, ret, rect.left, rect.top, rect.right, rect.bottom );
    fflush( stdout );
    getchar();
}

int main(void)
{
    BITMAPINFO info = { { sizeof(info.bmiHeader), 800, -600, 1, 32, BI_RGB } };
    POINT p = { 100, 100 }, p2 = { 300, 150 };
    RECT dirty = { 20, 20, 120, 120 };
    WNDCLASSW cls = { 0 };
    HWND below;

    cls.lpfnWndProc = DefWindowProcW;
    cls.hbrBackground = CreateSolidBrush( RGB( 0, 0, 200 ) );
    cls.lpszClassName = L"layered steps";
    RegisterClassW( &cls );
    below = CreateWindowExW( 0, cls.lpszClassName, L"below", WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_MAXIMIZE, 0, 0, 600, 400, NULL, NULL, NULL, NULL );
    pump( 700 );
    dc = CreateCompatibleDC( NULL );
    SelectObject( dc, CreateDIBSection( dc, &info, DIB_RGB_COLORS, (void **)&bits, NULL, 0 ) );
    hwnd = CreateWindowExW( WS_EX_LAYERED, cls.lpszClassName, L"layered", WS_POPUP, 0, 0, 200, 200, below, NULL, NULL, NULL );

    fill( 0xffc08000 );
    step( 1, &p, 200, 200, NULL, dc, ULW_ALPHA, 255 );
    ShowWindow( hwnd, SW_SHOWNA );
    step( 2, &p, 200, 200, NULL, dc, ULW_ALPHA, 255 );
    fill( 0x80004000 );
    step( 3, NULL, 0, 0, &dirty, dc, ULW_ALPHA, 255 );
    step( 4, &p2, 0, 0, NULL, NULL, 0, 255 );               /* only moved */
    step( 5, &p2, 400, 300, NULL, dc, ULW_ALPHA, 255 );
    fill( 0xff00c000 );
    step( 6, &p, 500, 350, &dirty, dc, ULW_ALPHA, 255 );    /* larger, only a part drawn */
    step( 7, &p, 500, 350, NULL, dc, ULW_ALPHA, 128 );
    step( 8, &p2, 150, 150, NULL, dc, ULW_ALPHA, 255 );
    SetWindowPos( hwnd, 0, 50, 50, 300, 280, SWP_NOZORDER | SWP_NOACTIVATE );
    step( 9, NULL, 0, 0, NULL, dc, ULW_COLORKEY, 255 );
    ShowWindow( hwnd, SW_HIDE );
    pump( 200 );
    fill( 0xffc000c0 );
    step( 10, &p2, 260, 260, NULL, dc, ULW_ALPHA, 255 );    /* hidden */
    ShowWindow( hwnd, SW_SHOWNA );
    step( 11, &p2, 260, 260, NULL, dc, ULW_ALPHA, 255 );
    /* small changes, Wine keeps the surface, its size is a multiple of 128 */
    fill( 0xff00c0c0 );
    step( 12, &p2, 280, 290, NULL, dc, ULW_ALPHA, 255 );
    fill( 0xffc08000 );
    step( 13, &p, 300, 310, NULL, dc, ULW_ALPHA, 255 );
    fill( 0xff00c000 );
    step( 14, &p2, 265, 270, NULL, dc, ULW_ALPHA, 255 );
    fill( 0xffc000c0 );
    step( 15, NULL, 370, 380, NULL, dc, ULW_ALPHA, 255 );
    return 0;
}
