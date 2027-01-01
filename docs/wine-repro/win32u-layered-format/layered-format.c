/* Keeps a layered window its picture when its surface gets another pixel format?
 *   layered-format.exe [mode]   started by layered-format.py
 * UpdateLayeredWindow() is called once. Then the display mode changes, and with an emulated mode the window gets a scaled surface of 32 bits
 * in place of the one of the driver, and the other way around afterwards. The program draws nothing again.
 * With "mode" the size of the window stays, and only the mode changes.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>

static int number;
static HWND window;
static BOOL mode_only;

static void look( const char *what )
{
    DWORD end = GetTickCount() + 700;
    char line[16];
    MSG msg;

    while ((int)(end - GetTickCount()) > 0)
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        Sleep( 5 );
    }
    printf( "LOOK %d %s\n", ++number, what );
    fflush( stdout );
    if (!fgets( line, sizeof(line), stdin )) ExitProcess( 2 );
}

static void mode( int width, int height, int size )
{
    DEVMODEA mode = {.dmSize = sizeof(mode), .dmFields = DM_PELSWIDTH | DM_PELSHEIGHT, .dmPelsWidth = width, .dmPelsHeight = height};
    LONG ret = ChangeDisplaySettingsA( width ? &mode : NULL, width ? CDS_FULLSCREEN : 0 );
    if (ret) { printf( "INVALID ChangeDisplaySettings %ld\n", ret ); fflush( stdout ); }
    /* the picture is copied to another surface when the size changes, and not for the mode alone */
    if (!mode_only) SetWindowPos( window, 0, 0, 0, size, size, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
}

/* nothing is drawn for WM_PAINT, other than the "static" class does */
static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT) { ValidateRect( hwnd, NULL ); return 0; }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

int main( int argc, char **argv )
{
    WNDCLASSA class = {.lpfnWndProc = proc, .lpszClassName = "layered-format"};
    BITMAPINFO info = {{sizeof(info.bmiHeader), 256, -256, 1, 32}};
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    POINT zero = {0, 0};
    SIZE size = {256, 256};
    HDC dc = CreateCompatibleDC( 0 );
    int i;
    DWORD *bits;

    mode_only = argc > 1;
    RegisterClassA( &class );
    window = CreateWindowExA( WS_EX_LAYERED, "layered-format", "", WS_POPUP | WS_VISIBLE, 0, 0, 256, 256, 0, 0, 0, 0 );
    SelectObject( dc, CreateDIBSection( dc, &info, DIB_RGB_COLORS, (void **)&bits, 0, 0 ) );
    /* red, green / blue, white: a mixed up format changes them */
    for (i = 0; i < 256 * 256; i++) bits[i] = i / 256 < 128 ? (i % 256 < 128 ? 0xffff0000 : 0xff00ff00) : (i % 256 < 128 ? 0xff0000ff : 0xffffffff);
    printf( "CASES 5\n" );
    if (!UpdateLayeredWindow( window, 0, NULL, &size, dc, &zero, 0, &blend, ULW_ALPHA )) printf( "INVALID UpdateLayeredWindow %lu\n", GetLastError() );
    look( "drawn once" );
    mode( 800, 600, 400 );
    look( "another mode, a scaled surface" );
    mode( 640, 480, 300 );
    look( "a third one" );
    mode( 0, 0, 600 );
    look( "back, the surface of the driver" );
    if (!UpdateLayeredWindow( window, 0, NULL, &size, dc, &zero, 0, &blend, ULW_ALPHA )) printf( "INVALID UpdateLayeredWindow %lu\n", GetLastError() );
    look( "drawn again" );
    printf( "DONE\n" );
    fflush( stdout );
    return 0;
}
