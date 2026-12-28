/* Does a window with a caption stay above its owner? AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   dialog-owner.exe [external]
 *
 * A main window (blue) and a dialog (green) that lies in the middle of it. In each case the main window is clicked in its upper left corner, then "after" says how much
 * of the dialog can be seen, in percent. For that the program reads the pixels of the screen.
 * external: for Wayland, where a program can neither read the screen nor know where its windows are. It prints "CASE name", waits for somebody to look, click and
 * look again, see dialog-owner.py, and goes on after an empty line on the standard input.
 * "order" is what Windows itself says: whether the dialog is above the main window, after the click. INVALID and exit code 2 if a step fails. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define MAIN RGB( 0, 0, 200 )
#define DIALOG RGB( 0, 200, 0 )
#define PANEL RGB( 200, 100, 0 )

static HWND main_window, dialog, panel;
static int external, invalid, count, clicked;

static void fail( const char *what )
{
    printf( "INVALID %s, error %lu\n", what, GetLastError() );
    fflush( stdout );
    invalid = 1;
}
#define ok( x ) do { if (!(x)) fail( #x ); } while (0)

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam )
{
    if (msg == WM_LBUTTONDOWN && hwnd == main_window) clicked++;
    if (msg == WM_ERASEBKGND)
    {
        RECT rect;
        HBRUSH brush = CreateSolidBrush( hwnd == main_window ? MAIN : hwnd == panel ? PANEL : DIALOG );
        GetClientRect( hwnd, &rect );
        FillRect( (HDC)wparam, &rect, brush );
        DeleteObject( brush );
        return 1;
    }
    return DefWindowProcW( hwnd, msg, wparam, lparam );
}

static void pump( int ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;

    do
    {
        while (PeekMessageW( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageW( &msg );
        if ((int)(end - GetTickCount()) > 0) MsgWaitForMultipleObjects( 0, NULL, FALSE, 10, QS_ALLINPUT );
    } while ((int)(end - GetTickCount()) > 0);
}

static HWND create( const WCHAR *name, DWORD style, DWORD exstyle, HWND owner, int x, int y, int width, int height )
{
    HWND hwnd = CreateWindowExW( exstyle, L"owner", name, style, x, y, width, height, owner, 0, 0, 0 );
    ok( hwnd != 0 );
    return hwnd;
}

static HWND create_dialog( HWND owner )
{
    HWND hwnd = create( L"dialog", WS_POPUP | WS_CAPTION | WS_SYSMENU, WS_EX_DLGMODALFRAME, owner, 300, 250, 260, 180 );
    ShowWindow( hwnd, SW_SHOW );
    UpdateWindow( hwnd );
    return hwnd;
}

static int seen(void)
{
    HDC hdc = GetDC( 0 );
    RECT rect;
    POINT pt = { 0, 0 };
    int x, y, found = 0;

    GetClientRect( dialog, &rect );
    ClientToScreen( dialog, &pt );
    for (y = 0; y < 10; y++)
        for (x = 0; x < 10; x++)
            found += GetPixel( hdc, pt.x + (x * 2 + 1) * rect.right / 20, pt.y + (y * 2 + 1) * rect.bottom / 20 ) == DIALOG;
    ReleaseDC( 0, hdc );
    return found;
}

static DWORD WINAPI wait_line( void *arg )
{
    char line[10];
    (void)arg;
    return !fgets( line, sizeof(line), stdin );
}

static void click(void)
{
    INPUT input[2] = {{0}};
    POINT pt = { 20, 20 };

    ClientToScreen( main_window, &pt );
    ok( SetCursorPos( pt.x, pt.y ) );
    input[0].type = input[1].type = INPUT_MOUSE;
    input[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
    input[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
    ok( SendInput( 2, input, sizeof(*input) ) == 2 );
}

/* disabled: the main window doesn't take the click, that is right then. below: nothing keeps the dialog above */
static void check( const char *name, BOOL disabled, BOOL below )
{
    HWND hwnd;
    int before = 0, after = 0;

    pump( 400 );
    clicked = 0;
    if (external)
    {
        HANDLE thread;
        printf( "CASE %d %s %s\n", count + 1, below ? "below" : "above", name );
        fflush( stdout );
        ok( (thread = CreateThread( 0, 0, wait_line, 0, 0, 0 )) != 0 );
        while (MsgWaitForMultipleObjects( 1, &thread, FALSE, 20000, QS_ALLINPUT ) == WAIT_OBJECT_0 + 1) pump( 0 );
        ok( !WaitForSingleObject( thread, 0 ) );
        CloseHandle( thread );
    }
    else
    {
        before = seen();
        click();
        pump( 500 );
        after = seen();
    }
    for (hwnd = GetTopWindow( 0 ); hwnd && hwnd != dialog && hwnd != main_window; hwnd = GetWindow( hwnd, GW_HWNDNEXT )) ;
    if (external) printf( "   order=%s\n", hwnd == dialog ? "above" : "below" );
    else printf( "%-46s before=%d after=%d order=%s\n", name, before, after, hwnd == dialog ? "above" : "below" );
    if ((clicked == 0) != disabled) fail( disabled ? "the main window got a click although it is disabled" : "the main window got no click" );
    fflush( stdout );
    count++;
}

static void set_panel_style( DWORD style )
{
    SetWindowLongW( panel, GWL_STYLE, style | WS_VISIBLE );
    ok( SetWindowPos( panel, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED ) );
}

static void done(void)
{
    if (dialog) DestroyWindow( dialog );
    if (panel) DestroyWindow( panel );
    dialog = panel = 0;
    pump( 200 );
}

int main( int argc, char **argv )
{
    WNDCLASSW cls = {0};

    external = argc > 1 && !strcmp( argv[1], "external" );
    cls.lpfnWndProc = proc;
    cls.lpszClassName = L"owner";
    cls.hCursor = LoadCursorW( 0, (const WCHAR *)IDC_ARROW );
    RegisterClassW( &cls );
    main_window = create( L"main", WS_OVERLAPPEDWINDOW, 0, 0, 50, 50, 800, 600 );
    ShowWindow( main_window, SW_SHOW );
    UpdateWindow( main_window );
    SetForegroundWindow( main_window );
    pump( 800 );
    if (external) printf( "CASES 13\n" );

    dialog = create_dialog( main_window );
    check( "owned by the main window", FALSE, FALSE );
    ShowWindow( dialog, SW_HIDE ); pump( 200 ); ShowWindow( dialog, SW_SHOW );
    check( "hidden and shown", FALSE, FALSE );
    SetWindowLongPtrW( dialog, GWLP_HWNDPARENT, 0 );
    check( "the owner is taken away", FALSE, TRUE );
    ok( SetWindowPos( dialog, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE ) );
    SetWindowLongPtrW( dialog, GWLP_HWNDPARENT, (LONG_PTR)main_window );
    ok( SetWindowPos( dialog, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE ) );
    check( "and given again", FALSE, FALSE );
    done();

    dialog = create_dialog( 0 );
    check( "no owner", FALSE, TRUE );
    done();

    panel = create( L"", WS_POPUP, WS_EX_TOOLWINDOW, main_window, 100, 150, 150, 300 );
    ShowWindow( panel, SW_SHOWNOACTIVATE ); UpdateWindow( panel );
    dialog = create_dialog( panel );
    check( "owned by a panel of the main window", FALSE, FALSE );
    done();

    /* the windows between the dialog and the main window change, the dialog itself doesn't */
    panel = create( L"", WS_POPUP, WS_EX_TOOLWINDOW, main_window, 100, 150, 150, 300 );
    ShowWindow( panel, SW_SHOWNOACTIVATE ); UpdateWindow( panel );
    dialog = create_dialog( panel );
    pump( 300 );
    set_panel_style( WS_POPUP | WS_CAPTION );
    check( "its owner, a panel, gets a caption", FALSE, FALSE );
    ShowWindow( panel, SW_HIDE );
    check( "and is hidden", FALSE, FALSE );
    ShowWindow( panel, SW_SHOWNOACTIVATE );
    check( "and is shown again", FALSE, FALSE );
    set_panel_style( WS_POPUP );
    check( "and loses the caption", FALSE, FALSE );
    ShowWindow( panel, SW_HIDE );
    check( "and is hidden without a caption", FALSE, FALSE );
    done();

    panel = create( L"", WS_POPUP, 0, main_window, 100, 150, 150, 300 );
    dialog = create_dialog( panel );
    check( "owned by a hidden window of the main window", FALSE, FALSE );
    done();

    dialog = create_dialog( main_window );
    EnableWindow( main_window, FALSE );
    check( "the main window is disabled", TRUE, FALSE );
    EnableWindow( main_window, TRUE );
    done();

    if (count != 13) fail( "a number of cases that isn't 13" );
    printf( "%d cases measured%s\n", count, invalid ? ", INVALID" : "" );
    return invalid ? 2 : 0;
}
