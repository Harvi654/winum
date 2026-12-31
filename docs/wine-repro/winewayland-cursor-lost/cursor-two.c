/* Two windows, each with a cursor of its own. The one of the left window is destroyed, and the pointer goes there from the right window and
 * back. Which picture does the compositor show? cursor-lost.py tells them apart by their hot spots, 3,3 left and 20,20 right.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
static HWND left, right;
static HCURSOR cursors[2];
static void pump( DWORD ms )
{
    DWORD start = GetTickCount(); MSG msg;
    do { while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg ); Sleep( 5 ); } while (GetTickCount() - start < ms);
}
static DWORD CALLBACK read_line( void *arg ) { char line[16]; return fgets( line, 16, stdin ) != NULL; }
static void look( const char *name, HWND window )
{
    HANDLE thread; CURSORINFO info = { sizeof(info) };
    /* the pointer stays where it is, the other window goes away below it */
    ShowWindow( window == left ? right : left, SW_HIDE ); ShowWindow( window, SW_SHOWMAXIMIZED );
    pump( 400 );
    printf( "CASE %s\n", name ); fflush( stdout );
    thread = CreateThread( NULL, 0, read_line, NULL, 0, NULL );
    while (WaitForSingleObject( thread, 0 )) pump( 20 );
    CloseHandle( thread );
    GetCursorInfo( &info );
    printf( "INFO the pointer has the %s cursor, flags %lu\n", info.hCursor == cursors[0] ? "left" : info.hCursor == cursors[1] ? "right" : info.hCursor ? "another" : "no", info.flags ); fflush( stdout );
}
static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_SETCURSOR && LOWORD(lp) == HTCLIENT) { SetCursor( cursors[hwnd == right] ); return TRUE; }
    return DefWindowProcA( hwnd, msg, wp, lp );
}
int main( void )
{
    WNDCLASSA class = {0, proc}; BYTE and[128], xor[128];
    memset( and, 0, sizeof(and) ); memset( xor, 0xff, sizeof(xor) );
    class.hInstance = GetModuleHandleA( NULL ); class.hbrBackground = GetStockObject( WHITE_BRUSH ); class.lpszClassName = "cursor-two";
    RegisterClassA( &class );
    cursors[0] = CreateCursor( 0, 3, 3, 32, 32, and, xor ); cursors[1] = CreateCursor( 0, 20, 20, 32, 32, and, xor );
    left = CreateWindowExA( 0, "cursor-two", "left", WS_OVERLAPPEDWINDOW, 0, 0, 900, 700, 0, 0, 0, 0 );
    right = CreateWindowExA( 0, "cursor-two", "right", WS_OVERLAPPEDWINDOW, 0, 0, 900, 700, 0, 0, 0, 0 );
    look( "left", left );
    look( "right", right );
    look( "left again", left );
    look( "right again", right );
    DestroyCursor( cursors[0] );
    look( "left, its cursor was destroyed", left );
    look( "right after that", right );
    look( "left once more", left );
    printf( "END\n" );
    return 0;
}
