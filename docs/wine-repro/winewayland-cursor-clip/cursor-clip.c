/* How far the mouse gets while a popup is the foreground window. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   cursor-clip.exe [external] [FIRST [LAST]]
 *
 * A maximized main window (a program doesn't know where a compositor puts another one) owns a popup. The mouse goes from the middle of the popup to five points: two inside the popup, two in the main window, and back. After each step the program asks
 * GetCursorPos(). What it wants is the point, or the nearest one inside of the rectangle that the case gave to ClipCursor().
 * Without "external" the program moves the mouse itself with SendInput(), which is what runs on Windows. With it, it prints "MOUSE x y", counted from the client area of the main window,
 * and waits for a line, see cursor-clip.py. Only that goes through the compositor.
 * Popups: "drawn" is layered with an alpha of its own for each pixel, only 60x60 in its middle are drawn. "solid" is an ordinary one, "none" none at all.
 * "dialog" has a caption, a compositor puts
 * it itself, in the middle of its owner. So everything here is in the middle. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum popup { NONE, SOLID, DRAWN, DRAWN_SCREEN, DIALOG };
enum clip { FREE, MAIN, INNER, POPUP, PART, SCREEN };
static const char *const popup_names[] = { "no popup", "solid", "drawn", "drawn, size of the screen", "dialog" };
static const char *const clip_names[] = { "no clip", "clip to main window", "clip to a part of main", "clip to the popup", "clip to a part of the popup", "clip to the screen" };

static const struct { enum popup popup; enum clip clip; } tests[] =
{
    { NONE, FREE }, { NONE, MAIN }, { NONE, INNER },
    { SOLID, FREE }, { SOLID, MAIN }, { SOLID, INNER }, { SOLID, POPUP }, { SOLID, PART }, { SOLID, SCREEN },
    { DRAWN, FREE }, { DRAWN, MAIN }, { DRAWN, INNER }, { DRAWN, POPUP }, { DRAWN, PART }, { DRAWN, SCREEN },
    { DRAWN_SCREEN, FREE }, { DRAWN_SCREEN, MAIN }, { DRAWN_SCREEN, INNER }, { DRAWN_SCREEN, SCREEN },
    { DIALOG, FREE }, { DIALOG, MAIN }, { DIALOG, INNER }, { DIALOG, POPUP }, { DIALOG, PART },
};
/* from the middle of the main window. The popup has 200x200 */
static const POINT points[] = { { 0, 0 }, { 20, 10 }, { 70, 70 }, { 150, 130 }, { -200, -150 }, { 0, 0 } };

static HWND main_window;
static POINT middle;
static int external;
static HANDLE go;

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam )
{
    if (msg == WM_SETCURSOR && LOWORD( lparam ) == HTCLIENT)
    {
        SetCursor( LoadCursorW( NULL, (const WCHAR *)IDC_ARROW ) );
        return TRUE;
    }
    return DefWindowProcW( hwnd, msg, wparam, lparam );
}

static void pump( DWORD ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;

    do
    {
        while (PeekMessageW( &msg, NULL, 0, 0, PM_REMOVE )) DispatchMessageW( &msg );
        MsgWaitForMultipleObjects( 0, NULL, FALSE, 10, QS_ALLINPUT );
    } while ((int)(end - GetTickCount()) > 0);
}

static DWORD CALLBACK reader( void *arg )
{
    char line[64];
    while (fgets( line, sizeof(line), stdin )) SetEvent( go );
    ExitProcess( 2 );
}

static HWND create( enum popup kind, const RECT *rect )
{
    int w = rect->right - rect->left, h = rect->bottom - rect->top, x, y;
    BITMAPINFO info = { { sizeof(info.bmiHeader), w, -h, 1, 32, BI_RGB } };
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    POINT pos = { rect->left, rect->top }, zero = { 0, 0 };
    SIZE size = { w, h };
    HBITMAP bitmap;
    DWORD *bits;
    HWND hwnd;
    HDC dc;
    int cx, cy;

    BOOL solid = kind == SOLID || kind == DIALOG;

    hwnd = CreateWindowExW( solid ? 0 : WS_EX_LAYERED, L"cursor clip popup", L"popup", kind == DIALOG ? WS_POPUP | WS_CAPTION | WS_SYSMENU : WS_POPUP, rect->left, rect->top, w, h, main_window, NULL, NULL, NULL );
    if (solid) { ShowWindow( hwnd, SW_SHOW ); return hwnd; }
    dc = CreateCompatibleDC( NULL );
    bitmap = CreateDIBSection( dc, &info, DIB_RGB_COLORS, (void **)&bits, NULL, 0 );
    SelectObject( dc, bitmap );
    memset( bits, 0, w * h * 4 );
    /* always around the first point */
    cx = middle.x + points[0].x - rect->left;
    cy = middle.y + points[0].y - rect->top;
    for (y = cy - 30; y < cy + 30; y++) for (x = cx - 30; x < cx + 30; x++) bits[y * w + x] = 0xffc08000;
    UpdateLayeredWindow( hwnd, NULL, &pos, &size, dc, &zero, 0, &blend, ULW_ALPHA );
    DeleteDC( dc );
    DeleteObject( bitmap );
    ShowWindow( hwnd, SW_SHOW );
    return hwnd;
}

static void move_mouse( POINT from, POINT to )
{
    int i;

    if (external)
    {
        POINT origin = { 0, 0 };
        ClientToScreen( main_window, &origin );
        printf( "MOUSE %ld %ld\n", middle.x + to.x - origin.x, middle.y + to.y - origin.y );
        fflush( stdout );
        while (WaitForSingleObject( go, 0 )) pump( 20 );
    }
    else for (i = 1; i <= 20; i++)
    {
        INPUT input = { INPUT_MOUSE };
        POINT pt = { from.x + (to.x - from.x) * i / 20, from.y + (to.y - from.y) * i / 20 };
        pt.x += middle.x;
        pt.y += middle.y;
        input.mi.dx = (pt.x * 65536 + 32768) / GetSystemMetrics( SM_CXSCREEN );
        input.mi.dy = (pt.y * 65536 + 32768) / GetSystemMetrics( SM_CYSCREEN );
        input.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE;
        SendInput( 1, &input, sizeof(input) );
        pump( 10 );
    }
    pump( 150 );
}

int main( int argc, char **argv )
{
    WNDCLASSW cls = { 0 };
    int i, j, first = 0, last = 0, count = ARRAYSIZE(tests);
    RECT screen, client, rect;

    for (i = 1; i < argc; i++) if (!strcmp( argv[i], "external" )) external = 1; else if (!first) first = last = atoi( argv[i] ); else last = atoi( argv[i] );
    if (!first) { first = 1; last = count; }
    cls.lpfnWndProc = proc;
    cls.hbrBackground = CreateSolidBrush( RGB( 0, 0, 200 ) );
    cls.lpszClassName = L"cursor clip main";
    RegisterClassW( &cls );
    cls.hbrBackground = CreateSolidBrush( RGB( 0, 160, 0 ) );
    cls.lpszClassName = L"cursor clip popup";
    RegisterClassW( &cls );
    SetRect( &screen, 0, 0, GetSystemMetrics( SM_CXSCREEN ), GetSystemMetrics( SM_CYSCREEN ) );
    go = CreateEventW( NULL, FALSE, FALSE, NULL );
    if (external) CloseHandle( CreateThread( NULL, 0, reader, NULL, 0, NULL ) );

    main_window = CreateWindowExW( 0, L"cursor clip main", L"main", WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_MAXIMIZE, 100, 100, 620, 460, NULL, NULL, NULL, NULL );
    SetForegroundWindow( main_window );
    pump( 1000 );
    printf( "CASES %d\n", last - first + 1 );
    for (i = 0; i < count; i++)
    {
        RECT clip, popup_rect;
        HWND popup = NULL;
        char text[600] = "";
        int bad = 0, invalid = 0;
        POINT from = points[0];

        if (i + 1 < first || i + 1 > last) continue;
        ClipCursor( NULL );
        SetForegroundWindow( main_window );
        pump( 200 );
        GetClientRect( main_window, &client );
        MapWindowPoints( main_window, NULL, (POINT *)&client, 2 );
        GetWindowRect( main_window, &rect );
        middle.x = (rect.left + rect.right) / 2;
        middle.y = (rect.top + rect.bottom) / 2;
        SetRect( &popup_rect, middle.x - 100, middle.y - 100, middle.x + 100, middle.y + 100 );
        /* like a menu of the right mouse button: the mouse is already there */
        move_mouse( from, from );
        if (tests[i].popup != NONE)
        {
            popup = create( tests[i].popup, tests[i].popup == DRAWN_SCREEN ? &screen : &popup_rect );
            SetForegroundWindow( popup );
            pump( 300 );
            if (GetForegroundWindow() != popup) invalid = 1;
        }
        clip = screen;
        if (tests[i].clip == MAIN) clip = client;
        if (tests[i].clip == INNER) SetRect( &clip, middle.x - 150, middle.y - 120, middle.x + 130, middle.y + 120 );
        if (tests[i].clip == POPUP) clip = popup_rect;
        if (tests[i].clip == PART) SetRect( &clip, middle.x - 20, middle.y - 20, middle.x + 30, middle.y + 30 );
        if (tests[i].clip != FREE && !ClipCursor( &clip )) invalid = 1;
        pump( 200 );
        for (j = 1; j < ARRAYSIZE(points); j++)
        {
            POINT want = points[j], got;
            move_mouse( from, want );
            from = want;
            want.x = max( clip.left, min( clip.right - 1, want.x + middle.x ) );
            want.y = max( clip.top, min( clip.bottom - 1, want.y + middle.y ) );
            GetCursorPos( &got );
            sprintf( text + strlen( text ), " %ld,%ld", got.x - middle.x, got.y - middle.y );
            if (abs( got.x - want.x ) > 1 || abs( got.y - want.y ) > 1)
            {
                sprintf( text + strlen( text ), "(%ld,%ld)", want.x - middle.x, want.y - middle.y );
                bad = 1;
            }
        }
        printf( "RESULT %d %s %2d %s, %s:%s\n", i + 2 - first, invalid ? "invalid" : bad ? "bad" : "good", i + 1, popup_names[tests[i].popup], clip_names[tests[i].clip], text );
        fflush( stdout );
        ClipCursor( NULL );
        if (popup) DestroyWindow( popup );
    }
    return 0;
}
