/* A layered window gets another region, another transparency and another size at once, in each of the six orders, and draws nothing again.
 *   layered-change.exe          started by layered-change.py
 *   layered-change.exe screen   for Windows: reads the points from the screen itself and prints what is there
 * Its picture is 256x256: red, green / blue, and the last quarter is transparent. Below it is a magenta window, its owner.
 * Afterwards all three are taken back at once. Changes no mode of the screen. AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>

static int number;
static HWND window, below;
static BOOL read_screen;

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_ERASEBKGND && hwnd == window) return 1;
    if (msg == WM_PAINT && hwnd == window) { ValidateRect( hwnd, NULL ); return 0; }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

static void wait( DWORD ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;
    while ((int)(end - GetTickCount()) > 0)
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        Sleep( 5 );
    }
}

/* the picture over magenta. right: everything from this column on is cut off */
static void look( const char *what, int alpha, int right )
{
    static const struct { int x, y, r, g, b, a; } points[] =
        {{40, 40, 255, 0, 0, 1}, {110, 110, 255, 0, 0, 1}, {150, 60, 0, 255, 0, 1}, {240, 110, 0, 255, 0, 1}, {60, 150, 0, 0, 255, 1},
         {60, 250, 0, 0, 255, 1}, {190, 190, 0, 0, 0, 0}, {330, 60, 0, 0, 0, 0}, {60, 330, 0, 0, 0, 0}};
    char line[16];
    unsigned int i;

    wait( 400 );
    if (read_screen)
    {
        unsigned int bad = 0;
        HDC dc = GetDC( 0 );
        for (i = 0; i < ARRAYSIZE(points); i++)
        {
            int a = points[i].a && points[i].x < right ? alpha : 0;
            COLORREF c = GetPixel( dc, 150 + points[i].x, 110 + points[i].y );
            int r = (points[i].r * a + 255 * (255 - a)) / 255, g = points[i].g * a / 255, b = (points[i].b * a + 255 * (255 - a)) / 255;
            if (abs( GetRValue(c) - r ) <= 6 && abs( GetGValue(c) - g ) <= 6 && abs( GetBValue(c) - b ) <= 6) continue;
            printf( "  %d,%d is %d,%d,%d expected %d,%d,%d\n", points[i].x, points[i].y, GetRValue(c), GetGValue(c), GetBValue(c), r, g, b );
            bad++;
        }
        ReleaseDC( 0, dc );
        printf( "CASE %d %s: %u of %u points differ\n", ++number, what, bad, (unsigned int)ARRAYSIZE(points) );
        fflush( stdout );
        return;
    }
    for (i = 0; i < ARRAYSIZE(points); i++)
    {
        int a = points[i].a && points[i].x < right ? alpha : 0;
        printf( "POINT %d %d %d %d %d\n", 100 + points[i].x, 60 + points[i].y, (points[i].r * a + 255 * (255 - a)) / 255, points[i].g * a / 255,
                (points[i].b * a + 255 * (255 - a)) / 255 );
    }
    printf( "LOOK %d %s\n", ++number, what );
    fflush( stdout );
    if (!fgets( line, sizeof(line), stdin )) ExitProcess( 2 );
}

static void change( char what, BOOL back )
{
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, back ? 255 : 128, AC_SRC_ALPHA};
    if (what == 'R') SetWindowRgn( window, back ? NULL : CreateRectRgn( 0, 0, 200, 1000 ), TRUE );
    if (what == 'S') SetWindowPos( window, 0, 0, 0, back ? 256 : 400, back ? 256 : 380, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
    if (what == 'T' && !UpdateLayeredWindow( window, 0, NULL, NULL, 0, NULL, 0, &blend, ULW_ALPHA ))
        printf( "INVALID UpdateLayeredWindow %lu\n", GetLastError() );
}

int main( int argc, char **argv )
{
    static const char orders[][4] = {"RTS", "RST", "TRS", "TSR", "SRT", "STR"};
    WNDCLASSA class = {.lpfnWndProc = proc, .lpszClassName = "layered-change", .hbrBackground = CreateSolidBrush( RGB(255, 0, 255) )};
    BITMAPINFO info = {{sizeof(info.bmiHeader), 256, -256, 1, 32}};
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    POINT zero = {0, 0};
    SIZE size = {256, 256};
    HDC dc = CreateCompatibleDC( 0 );
    unsigned int i, j;
    char text[60];
    DWORD *bits;

    read_screen = argc > 1;
    SetProcessDPIAware();
    RegisterClassA( &class );
    below = CreateWindowExA( 0, "layered-change", "below", WS_POPUP | WS_VISIBLE, 50, 50, 620, 500, 0, 0, 0, 0 );
    window = CreateWindowExA( WS_EX_LAYERED, "layered-change", "", WS_POPUP, 150, 110, 256, 256, below, 0, 0, 0 );
    SelectObject( dc, CreateDIBSection( dc, &info, DIB_RGB_COLORS, (void **)&bits, 0, 0 ) );
    for (i = 0; i < 256 * 256; i++) bits[i] = i / 256 < 128 ? (i % 256 < 128 ? 0xffff0000 : 0xff00ff00) : (i % 256 < 128 ? 0xff0000ff : 0);
    if (!UpdateLayeredWindow( window, 0, NULL, &size, dc, &zero, 0, &blend, ULW_ALPHA )) printf( "INVALID UpdateLayeredWindow %lu\n", GetLastError() );
    ShowWindow( window, SW_SHOWNA );
    if (read_screen) SetWindowPos( below, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE );
    printf( "CASES %u\n", 1 + 2 * (unsigned int)ARRAYSIZE(orders) );
    wait( 500 );
    look( "drawn once", 255, 1000 );
    for (i = 0; i < ARRAYSIZE(orders); i++)
    {
        for (j = 0; j < 3; j++) change( orders[i][j], FALSE );
        sprintf( text, "%s, region, transparency, size", orders[i] );
        look( text, 128, 200 );
        for (j = 0; j < 3; j++) change( orders[i][j], TRUE );
        sprintf( text, "%s, and back", orders[i] );
        look( text, 255, 1000 );
    }
    printf( "DONE\n" );
    fflush( stdout );
    return 0;
}
