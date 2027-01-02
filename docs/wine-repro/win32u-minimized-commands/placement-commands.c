/* MEASURE: what does SetWindowPlacement() make of a window with each command, and does the window still know that it was maximized? For R184.
 *   placement-commands.exe      safe on Windows, half a minute. It doesn't click and doesn't touch the mode of the screen
 * For each case a new window is shown, maximized or not, minimized or not, and SetWindowPlacement() is called with one of the commands 0 to 11,
 * with flags 0 or WPF_RESTORETOMAXIMIZED and another normal rectangle. Then the window is minimized, if it isn't, and restored. Printed are
 *   the state      n normal, m maximized, i minimized, h in front of it if it is hidden
 *   flags, show    what GetWindowPlacement() says, flags 2 is WPF_RESTORETOMAXIMIZED, and the normal rectangle
 * Nothing is judged here. AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>

static const char *const commands[] =
{
    "SW_HIDE", "SW_SHOWNORMAL", "SW_SHOWMINIMIZED", "SW_SHOWMAXIMIZED", "SW_SHOWNOACTIVATE", "SW_SHOW", "SW_MINIMIZE", "SW_SHOWMINNOACTIVE",
    "SW_SHOWNA", "SW_RESTORE", "SW_SHOWDEFAULT", "SW_FORCEMINIMIZE"
};
static const char *const starts[] = {"normal", "maximized", "normal and minimized", "maximized and minimized"};
static HWND window;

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

static const char *state( char *text )
{
    WINDOWPLACEMENT place = {sizeof(place)};
    GetWindowPlacement( window, &place );
    sprintf( text, "%s%s flags %u show %u at %ld,%ld %ldx%ld", IsWindowVisible( window ) ? "" : "h", IsIconic( window ) ? "i" : IsZoomed( window ) ? "m" : "n",
             place.flags, place.showCmd, place.rcNormalPosition.left, place.rcNormalPosition.top,
             place.rcNormalPosition.right - place.rcNormalPosition.left, place.rcNormalPosition.bottom - place.rcNormalPosition.top );
    return text;
}

int main(void)
{
    WNDCLASSA class = {.lpfnWndProc = DefWindowProcA, .lpszClassName = "placement-commands", .hbrBackground = (HBRUSH)(COLOR_WINDOW + 1)};
    WINDOWPLACEMENT place = {sizeof(place)};
    unsigned int start, cmd, flags, cases = 0;
    char text[3][100];
    HWND first;
    BOOL ret;

    RegisterClassA( &class );
    /* The first ShowWindow() of a program may take its command from STARTUPINFO. */
    first = CreateWindowExA( 0, "placement-commands", "first", WS_OVERLAPPEDWINDOW, 20, 20, 200, 100, 0, 0, 0, 0 );
    ShowWindow( first, SW_SHOW );
    wait( 300 );
    for (start = 0; start < ARRAYSIZE(starts); start++)
    for (cmd = 0; cmd < ARRAYSIZE(commands); cmd++)
    for (flags = 0; flags <= WPF_RESTORETOMAXIMIZED; flags += WPF_RESTORETOMAXIMIZED)
    {
        window = CreateWindowExA( 0, "placement-commands", "window", WS_OVERLAPPEDWINDOW, 60, 60, 300, 200, 0, 0, 0, 0 );
        if (!window)
        {
            printf( "INVALID no window, error %lu\n", GetLastError() );
            return 1;
        }
        ShowWindow( window, start % 2 ? SW_MAXIMIZE : SW_SHOW );
        wait( 60 );
        if (start >= 2)
        {
            ShowWindow( window, SW_MINIMIZE );
            wait( 60 );
        }
        state( text[0] );
        GetWindowPlacement( window, &place );
        place.flags = flags;
        place.showCmd = cmd;
        SetRect( &place.rcNormalPosition, 90, 100, 410, 340 );
        ret = SetWindowPlacement( window, &place );
        wait( 60 );
        printf( "CASE %s, %s flags %u: %s -> %s, returned %d", starts[start], commands[cmd], flags, text[0], state( text[1] ), !!ret );
        if (!IsIconic( window )) ShowWindow( window, SW_MINIMIZE );
        ShowWindow( window, SW_RESTORE );
        printf( ", then %s\n", state( text[2] ) );
        fflush( stdout );
        DestroyWindow( window );
        cases++;
    }
    printf( "DONE %u\n", cases );
    return 0;
}
