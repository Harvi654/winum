/* What is left of a cursor that is destroyed while the pointer has it? AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 * Asks after each step: is it still the cursor of the thread and of the pointer, and can its picture still be read. A driver that
 * draws the pointer needs the picture. The mouse is moved by the program. */
#include <windows.h>
#include <stdio.h>
#include "../common/watchdog.h"

static HCURSOR own;

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_SETCURSOR && own) { SetCursor( own ); return TRUE; }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

static void pump( DWORD ms )
{
    DWORD start = GetTickCount();
    MSG msg;
    do
    {
        while (GetTickCount() - start < ms && PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        Sleep( 1 );
    }
    while (GetTickCount() - start < ms);
}

static BOOL has_picture( HCURSOR cursor )
{
    ICONINFO info;
    if (!cursor || !GetIconInfo( cursor, &info )) return FALSE;
    if (info.hbmColor) DeleteObject( info.hbmColor );
    DeleteObject( info.hbmMask );
    return TRUE;
}

static void look( const char *step )
{
    CURSORINFO info = {sizeof(info)};
    BOOL ret = GetCursorInfo( &info );
    printf( "  %-36s thread has %-5s pointer has %-5s shown %d, picture of ours %d, of the pointer's %d\n", step, GetCursor() == own ? "it," : GetCursor() ? "other," : "none,",
            !ret ? "?," : info.hCursor == own ? "it," : info.hCursor ? "other," : "none,", (int)info.flags, has_picture( own ), has_picture( info.hCursor ) );
    fflush( stdout );
}

static HCURSOR create( int kind )
{
    BYTE and[128], xor[128];
    ICONINFO info = {FALSE, 5, 5};
    HCURSOR cursor;

    memset( and, 0, sizeof(and) );
    memset( xor, 0xff, sizeof(xor) );
    if (kind != 1) return CreateCursor( GetModuleHandleA( NULL ), 5, 5, 32, 32, and, xor );
    info.hbmMask = CreateBitmap( 32, 32, 1, 1, and );
    info.hbmColor = CreateBitmap( 32, 32, 1, 1, xor );
    cursor = (HCURSOR)CreateIconIndirect( &info );
    DeleteObject( info.hbmMask );
    DeleteObject( info.hbmColor );
    return cursor;
}

static DWORD CALLBACK destroy_thread( void *arg ) { return DestroyCursor( arg ); }

int main( void )
{
    static const char *names[] = {"CreateCursor", "CreateIconIndirect", "destroyed by another thread", "not in use when it is destroyed"};
    WNDCLASSA class = {0, proc};
    HCURSOR arrow, old;
    int kind, i;
    HWND hwnd;

    start_watchdog( 40 );
    class.hInstance = GetModuleHandleA( NULL );
    class.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    class.lpszClassName = "cursor-destroyed";
    RegisterClassA( &class );
    arrow = LoadCursorA( NULL, (LPCSTR)IDC_ARROW );
    hwnd = CreateWindowExA( WS_EX_TOPMOST, "cursor-destroyed", "cursor-destroyed", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 60, 60, 400, 300, 0, 0, 0, 0 );
    SetForegroundWindow( hwnd );
    for (kind = 0; kind < 4; kind++)
    {
        DWORD error, ret;
        printf( "%s\n", names[kind] );
        own = create( kind );
        for (i = 0; i < 10; i++) { SetCursorPos( 200 + i * 3, 200 + i ); pump( 20 ); }
        look( "in use" );
        old = own;
        if (kind == 3)
        {
            own = arrow;
            SetCursorPos( 210, 220 );
            pump( 100 );
            own = old;
        }
        SetLastError( 0xdeadbeef );
        if (kind == 2)
        {
            HANDLE thread = CreateThread( NULL, 0, destroy_thread, own, 0, NULL );
            WaitForSingleObject( thread, 2000 );
            GetExitCodeThread( thread, &ret );
            CloseHandle( thread );
        }
        else ret = DestroyCursor( own );
        error = GetLastError();
        printf( "  DestroyCursor returns %d, error %lx\n", (int)ret, error );
        look( "destroyed" );
        for (i = 0; i < 10; i++) { SetCursorPos( 240 + i * 3, 210 + i ); pump( 20 ); }
        look( "the mouse moved, SetCursor again" );
        ShowWindow( hwnd, SW_HIDE );
        pump( 100 );
        ShowWindow( hwnd, SW_SHOW );
        SetCursorPos( 250, 200 );
        pump( 200 );
        look( "the window hidden and shown" );
        own = arrow;
        SetCursorPos( 260, 210 );
        pump( 100 );
        SetCursor( arrow );
        own = old;
        look( "the arrow set" );
        SetLastError( 0xdeadbeef );
        ret = DestroyCursor( own );
        error = GetLastError();
        printf( "  DestroyCursor once more returns %d, error %lx\n", (int)ret, error );
        look( "after that" );
        own = 0;
    }
    printf( "END\n" );
    return 0;
}
