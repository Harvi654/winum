/* Windows that fill the screen and change their state before or after the desktop has answered. Is the state at the end the one that the program
 * asked for last? AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   state-changes.exe [WAIT [FIRST LAST [ROUNDS]]]     WAIT is the time between two steps in ms, 0 without one. The steps are then done before
 *                                                      any message is read
 *
 * Run it with WAYLAND_DEBUG=1 and give what comes to state-changes.py. On Windows it runs by itself. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
static int width, height, wait_ms;
static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_PAINT) { PAINTSTRUCT ps; BeginPaint( hwnd, &ps ); EndPaint( hwnd, &ps ); return 0; }
    return DefWindowProcA( hwnd, msg, wp, lp );
}
static void pump( int ms )
{
    DWORD start = GetTickCount(); MSG msg;
    if (!ms) return;
    do { while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg ); Sleep( 2 ); } while (GetTickCount() - start < ms);
}
/* the steps: M maximize, m minimize, R restore, N normal, h hide, s show, o another owner, z small, Z the whole screen */
enum { ORDINARY, LAYERED, ALONE, NO_BORDER };
static const struct { const char *name, *steps; int kind; char end; } cases[] =
{
    { "maximized", "M", ORDINARY, 'M' },
    { "maximized, minimized, restored", "MmR", ORDINARY, 'M' },
    { "maximized, minimized", "Mm", ORDINARY, 'm' },
    { "maximized, hidden, shown", "Mhs", ORDINARY, 'M' },
    { "maximized, normal", "MN", ORDINARY, 'N' },
    { "maximized, normal, maximized", "MNM", ORDINARY, 'M' },
    { "maximized, hidden, another owner, shown", "Mhos", ORDINARY, 'M' },
    { "maximized, minimized, hidden, shown, restored", "MmhsR", ORDINARY, 'M' },
    { "layered, whole screen", "Zs", LAYERED, 'Z' },
    { "layered, whole screen, hidden, another owner, shown", "Zshos", LAYERED, 'Z' },
    { "layered, whole screen, minimized, restored", "ZsmR", LAYERED, 'Z' },
    { "layered, whole screen, small", "Zsz", LAYERED, 'z' },
    { "layered, small, whole screen", "zsZ", LAYERED, 'Z' },
    { "popup without an owner, whole screen, small", "Zsz", ALONE, 'z' },
    { "no sizing border, maximized, normal", "MN", NO_BORDER, 'N' },
};
int main( int argc, char **argv )
{
    WNDCLASSA class = { 0, proc }; int i, first = 0, last = ARRAYSIZE(cases) - 1, rounds = 1, count = 0, bad = 0; RECT rect, work;
    if (argc > 1) wait_ms = atoi( argv[1] );
    if (argc > 3) { first = atoi( argv[2] ); last = min( atoi( argv[3] ), last ); }
    if (argc > 4) rounds = atoi( argv[4] );
    class.hInstance = GetModuleHandleA( NULL ); class.hbrBackground = GetStockObject( GRAY_BRUSH ); class.lpszClassName = "state-changes";
    RegisterClassA( &class );
    width = GetSystemMetrics( SM_CXSCREEN ); height = GetSystemMetrics( SM_CYSCREEN );
    SystemParametersInfoA( SPI_GETWORKAREA, 0, &work, 0 );
    printf( "screen %dx%d, %d ms between the steps\n", width, height, wait_ms );
    for (; rounds > 0; rounds--) for (i = first; i <= last; i++, count++)
    {
        HWND owner, other, hwnd; const char *step; BOOL right; int w, h;
        fprintf( stderr, "### CASE %d\n", i ); fflush( stderr );
        owner = CreateWindowExA( 0, "state-changes", "owner", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 100, 100, 500, 400, 0, 0, 0, 0 );
        other = CreateWindowExA( 0, "state-changes", "other", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 200, 150, 500, 400, 0, 0, 0, 0 );
        hwnd = CreateWindowExA( cases[i].kind == LAYERED ? WS_EX_LAYERED : 0, "state-changes", "window",
                                cases[i].kind == ORDINARY ? WS_OVERLAPPEDWINDOW : cases[i].kind == NO_BORDER ? WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME : WS_POPUP,
                                150, 120, 400, 300, cases[i].kind == LAYERED || strchr( cases[i].steps, 'o' ) ? owner : 0, 0, 0, 0 );
        if (cases[i].kind == LAYERED) SetLayeredWindowAttributes( hwnd, 0, 200, LWA_ALPHA );
        pump( 300 );
        fprintf( stderr, "### STEPS %d\n", i ); fflush( stderr );
        for (step = cases[i].steps; *step; step++)
        {
            switch (*step)
            {
            case 'M': ShowWindow( hwnd, SW_MAXIMIZE ); break;
            case 'm': ShowWindow( hwnd, SW_MINIMIZE ); break;
            case 'R': ShowWindow( hwnd, SW_RESTORE ); break;
            case 'N': ShowWindow( hwnd, SW_SHOWNORMAL ); break;
            case 'h': ShowWindow( hwnd, SW_HIDE ); break;
            case 's': ShowWindow( hwnd, SW_SHOWNA ); break;
            case 'o': SetWindowLongPtrA( hwnd, GWLP_HWNDPARENT, (LONG_PTR)other ); break;
            case 'z': SetWindowPos( hwnd, 0, 150, 120, 400, 300, SWP_NOZORDER | SWP_NOACTIVATE ); break;
            case 'Z': SetWindowPos( hwnd, 0, 0, 0, width, height, SWP_NOZORDER | SWP_NOACTIVATE ); break;
            }
            pump( wait_ms );
        }
        pump( 900 );
        GetWindowRect( hwnd, &rect ); w = rect.right - rect.left; h = rect.bottom - rect.top;
        switch (cases[i].end)
        {
        case 'M': right = IsZoomed( hwnd ) && !IsIconic( hwnd ) && w >= work.right - work.left && h >= work.bottom - work.top; break;
        case 'm': right = IsIconic( hwnd ); break;
        case 'N': right = !IsZoomed( hwnd ) && !IsIconic( hwnd ) && w == 400 && h == 300; break;
        case 'Z': right = !IsIconic( hwnd ) && w == width && h == height; break;
        default: right = !IsIconic( hwnd ) && w == 400 && h == 300; break;
        }
        bad += !right;
        printf( "CASE %d %s %s: at the end%s%s%s, %dx%d at %ld,%ld\n", i, right ? "right" : "WRONG", cases[i].name, IsZoomed( hwnd ) ? " maximized" : "",
                IsIconic( hwnd ) ? " minimized" : "", IsWindowVisible( hwnd ) ? " visible" : " hidden", w, h, rect.left, rect.top );
        fflush( stdout );
        fprintf( stderr, "### END %d\n", i ); fflush( stderr );
        DestroyWindow( hwnd ); DestroyWindow( other ); DestroyWindow( owner );
        pump( 200 );
    }
    printf( "%d cases, %d wrong\n", count, bad );
    return bad ? 1 : 0;
}
