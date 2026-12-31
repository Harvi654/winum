/* Does the pointer stay visible when a window gets another surface, or its cursor is destroyed?
 * cursor-lost.py moves the mouse and reads what the compositor is told. AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
static void pump( DWORD ms )
{
    DWORD start = GetTickCount(); MSG msg;
    do { while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg ); Sleep( 5 ); } while (GetTickCount() - start < ms);
}
static DWORD CALLBACK read_line( void *arg ) { char line[16]; return fgets( line, 16, stdin ) != NULL; }
static void look( const char *name )
{
    HANDLE thread; CURSORINFO info = { sizeof(info) };
    pump( 400 );
    GetCursorInfo( &info );
    printf( "CASE %s | shown %lu cursor %d\n", name, info.flags, info.hCursor != 0 ); fflush( stdout );
    thread = CreateThread( NULL, 0, read_line, NULL, 0, NULL );
    while (WaitForSingleObject( thread, 0 )) pump( 20 );
    CloseHandle( thread );
}
static HWND other;
static HCURSOR own;
static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_SETCURSOR && own && hwnd != other && LOWORD(lp) == HTCLIENT) { SetCursor( own ); return TRUE; }
    return DefWindowProcA( hwnd, msg, wp, lp );
}
int main( void )
{
    WNDCLASSA class = {0, proc};
    BYTE and[128], xor[128]; HWND window; HCURSOR first;
    memset( and, 0, sizeof(and) ); memset( xor, 0xff, sizeof(xor) );
    class.hInstance = GetModuleHandleA( NULL ); class.hCursor = LoadCursorA( NULL, (LPCSTR)IDC_ARROW );
    class.hbrBackground = GetStockObject( WHITE_BRUSH ); class.lpszClassName = "cursor-lost";
    RegisterClassA( &class );
    window = CreateWindowExA( 0, "cursor-lost", "cursor-lost", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 0, 0, 900, 700, 0, 0, 0, 0 );
    ShowWindow( window, SW_MAXIMIZE );
    look( "at first" );
    ShowWindow( window, SW_HIDE ); pump( 200 ); ShowWindow( window, SW_SHOW );
    look( "hidden and shown" );
    ShowWindow( window, SW_HIDE ); ShowWindow( window, SW_SHOW );
    look( "hidden and shown at once" );
    other = CreateWindowExA( 0, "cursor-lost", "other", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 0, 0, 900, 700, window, 0, 0, 0 );
    ShowWindow( other, SW_MAXIMIZE );
    look( "another window above" );
    DestroyWindow( other );
    look( "and closed" );
    own = CreateCursor( 0, 0, 0, 32, 32, and, xor );
    look( "a cursor of its own" );
    first = own; own = CreateCursor( 0, 0, 0, 32, 32, and, xor ); DestroyCursor( first );
    look( "a new one, the old one destroyed" );
    DestroyCursor( own );
    ShowWindow( window, SW_HIDE ); pump( 200 ); ShowWindow( window, SW_SHOW );
    look( "destroyed, hidden and shown" );
    own = 0;
    look( "the arrow again" );
    own = CreateCursor( 0, 0, 0, 32, 32, and, xor );
    look( "a cursor of its own again" );
    other = CreateWindowExA( 0, "cursor-lost", "other", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 0, 0, 900, 700, window, 0, 0, 0 );
    ShowWindow( other, SW_MAXIMIZE );
    look( "another window with an arrow above" );
    DestroyCursor( own );
    DestroyWindow( other );
    look( "the cursor below destroyed, closed" );
    own = 0;
    look( "the arrow at the end" );
    printf( "END\n" );
    return 0;
}
