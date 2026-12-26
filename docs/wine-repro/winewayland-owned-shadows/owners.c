/* owners.c - owned windows whose owner is hidden, disabled, minimized or not active. AI-assisted (Claude), LGPL-2.1-or-later.
 *
 *   owners.exe CASE
 *
 * main owns a panel, the panel owns a popup. Prints for every step what the program sees: which windows are visible, enabled and
 * active, the place of the popup, and which window is at the middle of the popup. Runs on Windows too. Cases:
 *   hidden     the panel is never shown, main is hidden later and shown again
 *   later      the panel is shown after the popup, then hidden, then shown again
 *   disabled   main is disabled, as by a modal dialog, and the popup is a dialog with a caption
 *   minimized  main is minimized and restored
 *   activate   the popup is activated, then main, then the popup is closed
 *   moved      main is moved while the panel is hidden, the popup must keep its place
 *   chain      main, panel and popup are visible and the panel is active, main is hidden and shown again, the popup keeps its owner
 *   newowner   the popup gets another visible owner
 */
#include <windows.h>
#include <stdio.h>

static HWND top, other, panel, popup;

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_MOUSEACTIVATE) printf( "  mouse activate\n" );
    return DefWindowProcA( hwnd, msg, wp, lp );
}

static void pump( DWORD ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;
    do
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        Sleep( 5 );
    } while ((int)(end - GetTickCount()) > 0);
}

static const char *name( HWND hwnd )
{
    return !hwnd ? "none" : hwnd == top ? "main" : hwnd == panel ? "panel" : hwnd == popup ? "popup" : hwnd == other ? "other" : "foreign";
}

static void step( const char *text )
{
    RECT rect;
    POINT pt;
    pump( 400 );
    GetWindowRect( popup, &rect );
    pt.x = (rect.left + rect.right) / 2;
    pt.y = (rect.top + rect.bottom) / 2;
    printf( "%-16s visible main %d panel %d popup %d enabled %d iconic %d active %-7s foreground %-7s popup %ld,%ld at its middle %s\n", text,
            IsWindowVisible( top ), IsWindowVisible( panel ), IsWindowVisible( popup ), IsWindowEnabled( top ), IsIconic( top ),
            name( GetActiveWindow() ), name( GetForegroundWindow() ), rect.left, rect.top, name( WindowFromPoint( pt ) ) );
    fprintf( stderr, "OWNERS %s\n", text ); /* finds the step in a trace */
    fflush( stdout );
}

int main( int argc, char **argv )
{
    WNDCLASSA cls = { 0, proc, 0, 0, GetModuleHandleA( 0 ), 0, 0, (HBRUSH)(COLOR_WINDOW + 1), 0, "owners_test" };
    const char *mode = argc > 1 ? argv[1] : "hidden";
    DWORD style = strcmp( mode, "disabled" ) ? WS_POPUP | WS_BORDER : WS_POPUP | WS_CAPTION | WS_SYSMENU;

    RegisterClassA( &cls );
    if (!strcmp( mode, "newowner" )) other = CreateWindowA( "owners_test", "other", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 600, 60, 400, 400, 0, 0, 0, 0 );
    top = CreateWindowA( "owners_test", "main", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 40, 40, 700, 500, 0, 0, 0, 0 );
    panel = CreateWindowExA( WS_EX_TOOLWINDOW, "owners_test", "panel", WS_POPUP | WS_BORDER, 150, 150, 250, 250, top, 0, 0, 0 );
    popup = CreateWindowExA( WS_EX_TOOLWINDOW, "owners_test", "popup", style, 200, 200, 120, 100, panel, 0, 0, 0 );
    step( "start" );
    if (!strcmp( mode, "disabled" )) EnableWindow( top, FALSE );
    if (!strcmp( mode, "chain" )) { ShowWindow( panel, SW_SHOWNA ); step( "panel shown" ); }
    ShowWindow( popup, SW_SHOW ); step( "popup shown" );
    if (!strcmp( mode, "hidden" ) || !strcmp( mode, "chain" ))
    {
        if (!strcmp( mode, "chain" )) { SetActiveWindow( panel ); step( "panel activated" ); }
        ShowWindow( top, SW_HIDE ); step( "main hidden" );
        ShowWindow( top, SW_SHOWNA ); step( "main shown" );
    }
    else if (!strcmp( mode, "later" ))
    {
        ShowWindow( panel, SW_SHOWNA ); step( "panel shown" );
        ShowWindow( panel, SW_HIDE ); step( "panel hidden" );
        ShowWindow( panel, SW_SHOWNA ); step( "panel shown" );
    }
    else if (!strcmp( mode, "disabled" ))
    {
        SetActiveWindow( top ); step( "main activated" );
        EnableWindow( top, TRUE );
        ShowWindow( popup, SW_HIDE ); step( "popup hidden" );
    }
    else if (!strcmp( mode, "minimized" ))
    {
        ShowWindow( top, SW_MINIMIZE ); step( "main minimized" );
        ShowWindow( top, SW_RESTORE ); step( "main restored" );
    }
    else if (!strcmp( mode, "activate" ))
    {
        SetActiveWindow( top ); step( "main activated" );
        SetActiveWindow( popup ); step( "popup activated" );
        DestroyWindow( popup ); popup = panel; step( "popup closed" );
    }
    else if (!strcmp( mode, "moved" ))
    {
        SetWindowPos( top, 0, 90, 70, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE ); step( "main moved" );
        SetWindowPos( popup, 0, 210, 220, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE ); step( "popup moved" );
    }
    else if (!strcmp( mode, "newowner" ))
    {
        SetWindowLongPtrA( popup, GWLP_HWNDPARENT, (LONG_PTR)other ); step( "owner changed" );
        SetWindowPos( popup, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED ); step( "frame changed" );
    }
    return 0;
}
