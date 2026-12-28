/* What a layered window shows where it was never drawn, for Windows. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 * UpdateLayeredWindowIndirect() can give a window a new size and at the same time only a part of the picture, prcDirty. This prints the colors on the screen then, at four points:
 *   part  inside of prcDirty, in the old and the new size
 *   old   outside of prcDirty, inside of the old size
 *   new   outside of prcDirty, only in the new size
 *   edge  the last pixel of the new size
 * The window behind is 0000c8, the first picture c08000, the second one 00c000. Reads the screen with GetPixel(), which says nothing with Wine's Wayland driver. */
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

static DWORD color( int x, int y )
{
    HDC screen = GetDC( NULL );
    COLORREF c = GetPixel( screen, 200 + x, 200 + y );
    ReleaseDC( NULL, screen );
    return RGB( GetBValue( c ), GetGValue( c ), GetRValue( c ) );
}

static void update( const char *name, int w, int h, const RECT *dirty, DWORD fill )
{
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    POINT pos = { 200, 200 }, zero = { 0, 0 };
    SIZE size = { w, h };
    UPDATELAYEREDWINDOWINFO info = { sizeof(info), NULL, &pos, &size, dc, &zero, 0, &blend, ULW_ALPHA, dirty };
    BOOL ret;
    int i;

    for (i = 0; i < 400 * 400; i++) bits[i] = fill;
    SetLastError( 0xdeadbeef );
    ret = UpdateLayeredWindowIndirect( hwnd, &info );
    printf( "%-28s ret %d error %lx", name, ret, ret ? 0 : GetLastError() );
    ShowWindow( hwnd, SW_SHOWNA );
    pump( 500 );
    printf( "  part %06lx old %06lx new %06lx edge %06lx\n", color( 30, 30 ), color( 80, 80 ), color( 150, 150 ), color( w - 1, h - 1 ) );
    fflush( stdout );
}

static void create( HWND below )
{
    if (hwnd) DestroyWindow( hwnd );
    hwnd = CreateWindowExW( WS_EX_LAYERED | WS_EX_TOPMOST, L"layered part", L"layered", WS_POPUP, 200, 200, 100, 100, below, NULL, NULL, NULL );
}

int main(void)
{
    BITMAPINFO info = { { sizeof(info.bmiHeader), 400, -400, 1, 32, BI_RGB } };
    RECT dirty = { 10, 10, 50, 50 };
    WNDCLASSW cls = { 0 };
    HWND below;

    cls.lpfnWndProc = DefWindowProcW;
    cls.hbrBackground = CreateSolidBrush( RGB( 0, 0, 200 ) );
    cls.lpszClassName = L"layered part";
    RegisterClassW( &cls );
    below = CreateWindowExW( WS_EX_TOPMOST, cls.lpszClassName, L"below", WS_POPUP | WS_VISIBLE, 100, 100, 600, 600, NULL, NULL, NULL, NULL );
    pump( 500 );
    dc = CreateCompatibleDC( NULL );
    SelectObject( dc, CreateDIBSection( dc, &info, DIB_RGB_COLORS, (void **)&bits, NULL, 0 ) );

    create( below );
    update( "first, only a part", 100, 100, &dirty, 0xffc08000 );
    create( below );
    update( "first, all", 100, 100, NULL, 0xffc08000 );
    update( "same size, a part", 100, 100, &dirty, 0xff00c000 );
    create( below );
    update( "first, all", 100, 100, NULL, 0xffc08000 );
    update( "larger, a part", 200, 200, &dirty, 0xff00c000 );
    update( "larger again, a part", 300, 300, &dirty, 0xff00c000 );
    update( "all", 300, 300, NULL, 0xffc08000 );
    update( "smaller, a part", 200, 200, &dirty, 0xff00c000 );
    return 0;
}
