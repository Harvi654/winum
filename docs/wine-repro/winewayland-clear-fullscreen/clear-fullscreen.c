/* A window over the whole screen that is mostly transparent, as a program uses for a menu that isn't a rectangle. What is seen below it?
 *   clear-fullscreen.exe           for clear-fullscreen.py, which looks at the screen at each LOOK, and clicks at each CLICK
 * A green window, and over it a second one with a red square in its middle. The green one is maximized, because nobody knows where a
 * compositor puts any other one. Each case prints
 *   LOOK name x,y of the green below the clear part, x,y of the red
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>

static HWND below;
static int clicks_below, clicks_above;

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_LBUTTONDOWN)
    {
        if (hwnd == below) clicks_below++;
        else clicks_above++;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

static void wait( int ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;
    while ((int)(end - GetTickCount()) > 0)
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        Sleep( 5 );
    }
}

/* The answer comes from another thread, so that our windows go on. */
static DWORD WINAPI read_line( void *arg ) { char line[16]; return !fgets( line, sizeof(line), stdin ); }

static void ask( const char *what, const char *name, POINT green, POINT red )
{
    HANDLE thread;
    printf( "%s %s %ld,%ld %ld,%ld\n", what, name, green.x, green.y, red.x, red.y );
    fflush( stdout );
    thread = CreateThread( NULL, 0, read_line, NULL, 0, NULL );
    while (WaitForSingleObject( thread, 0 )) wait( 20 );
    CloseHandle( thread );
}

static void paint( HWND hwnd, int width, int height )
{
    BITMAPINFO info = {{sizeof(info.bmiHeader), width, -height, 1, 32}};
    HDC screen = GetDC( 0 ), dc = CreateCompatibleDC( screen );
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    SIZE size = {width, height};
    POINT origin = {0};
    DWORD *bits;
    HBITMAP bitmap = CreateDIBSection( dc, &info, DIB_RGB_COLORS, (void **)&bits, 0, 0 );
    int x, y;

    for (y = height / 2 - 50; y < height / 2 + 50; y++) for (x = width / 2 - 50; x < width / 2 + 50; x++) bits[y * width + x] = 0xffdc0000;
    SelectObject( dc, bitmap );
    if (!UpdateLayeredWindow( hwnd, screen, NULL, &size, dc, &origin, 0, &blend, ULW_ALPHA )) printf( "INVALID UpdateLayeredWindow %lu\n", GetLastError() );
    DeleteDC( dc );
    DeleteObject( bitmap );
    ReleaseDC( 0, screen );
}

int main(void)
{
    WNDCLASSA class = {.lpfnWndProc = proc, .lpszClassName = "clear-below", .hbrBackground = CreateSolidBrush( RGB( 0, 200, 0 ) ), .hCursor = LoadCursorA( 0, (char *)IDC_ARROW )};
    WNDCLASSA above_class = {.lpfnWndProc = proc, .lpszClassName = "clear-above", .hCursor = LoadCursorA( 0, (char *)IDC_ARROW ), .hbrBackground = CreateSolidBrush( RGB( 220, 0, 0 ) )};
    static const struct { const char *name; BOOL owned, layered; int less; DWORD ex_style; BOOL maximized, active; } tests[] =
    {
        {"opaque-full",             TRUE,  FALSE, 0, 0, TRUE, TRUE},
        {"clear-owned-full",        TRUE,  TRUE,  0, 0, TRUE, TRUE},
        {"clear-owned-one-less",    TRUE,  TRUE,  1, 0, TRUE, TRUE},
        {"clear-owned-work-area",   TRUE,  TRUE, -1, 0, TRUE, TRUE},
        {"clear-alone-full",        FALSE, TRUE,  0, 0, TRUE, TRUE},
        {"clear-alone-one-less",    FALSE, TRUE,  1, 0, TRUE, TRUE},
        {"clear-topmost-tool-full", TRUE,  TRUE,  0, WS_EX_TOPMOST | WS_EX_TOOLWINDOW, TRUE, TRUE},
        {"clear-noactivate-full",   TRUE,  TRUE,  0, WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, TRUE, FALSE},
        {"clear-full-over-a-normal-window", TRUE, TRUE, 0, 0, FALSE, TRUE},
    };
    int i, width = GetSystemMetrics( SM_CXSCREEN ), height = GetSystemMetrics( SM_CYSCREEN );
    RECT rect, work;

    RegisterClassA( &class );
    RegisterClassA( &above_class );
    printf( "SCREEN %d %d\n", width, height );
    for (i = 0; i < ARRAYSIZE(tests); i++)
    {
        int x = 0, y = 0, w = width - tests[i].less, h = height - tests[i].less;
        POINT green, red;
        HWND above;

        below = CreateWindowExA( 0, "clear-below", "below", WS_OVERLAPPEDWINDOW | (tests[i].maximized ? WS_MAXIMIZE : 0) | WS_VISIBLE, 100, 80, 900, 600, 0, 0, 0, 0 );
        wait( 500 );
        GetWindowRect( below, &rect );
        green.x = max( rect.left, 0 ) + 150;
        green.y = max( rect.top, 0 ) + 150;
        if (tests[i].less < 0)
        {
            SystemParametersInfoA( SPI_GETWORKAREA, 0, &work, 0 );
            x = work.left; y = work.top; w = work.right - work.left; h = work.bottom - work.top;
        }
        above = CreateWindowExA( tests[i].ex_style | (tests[i].layered ? WS_EX_LAYERED : 0), "clear-above", "above", WS_POPUP, x, y, w, h,
                                 tests[i].owned ? below : 0, 0, 0, 0 );
        if (tests[i].layered) paint( above, w, h );
        ShowWindow( above, tests[i].active ? SW_SHOW : SW_SHOWNOACTIVATE );
        wait( 1100 ); /* some compositors fade it in */
        red.x = x + w / 2;
        red.y = y + h / 2;
        ask( "LOOK", tests[i].name, green, red );
        clicks_below = clicks_above = 0;
        if (tests[i].layered)
        {
            ask( "CLICK", tests[i].name, green, red );
            wait( 200 );
            printf( "GOT clear part: below %d above %d\n", clicks_below, clicks_above );
        }
        DestroyWindow( above );
        DestroyWindow( below );
        wait( 300 );
    }
    return 0;
}
