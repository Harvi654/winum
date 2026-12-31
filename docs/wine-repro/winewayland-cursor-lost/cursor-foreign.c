/* A window of another process in the window of a program, as a browser has it, with a cursor of its own. Is the pointer seen, and is it the
 * same arrow? cursor-lost.py moves the mouse and reads what the compositor is told. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 * The parent has two halves, both with the arrow of the system. The left one is a child window of the other process. The mouse is there. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
enum { ARROW, HAND, OWN, NOTHING, NEW_OWN, HIDE, SHOW, CLOSE, LEAVE };
static HCURSOR now;
static void pump( DWORD ms )
{
    DWORD start = GetTickCount(); MSG msg;
    do { while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg ); Sleep( 5 ); } while (GetTickCount() - start < ms);
}
static HCURSOR own_cursor(void)
{
    BYTE and[128], xor[128];
    memset( and, 0, sizeof(and) ); memset( xor, 0xff, sizeof(xor) );
    return CreateCursor( 0, 0, 0, 32, 32, and, xor );
}
static LRESULT CALLBACK child_proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    HCURSOR old = now;
    if (msg == WM_SETCURSOR) { SetCursor( now ); return TRUE; }
    if (msg != WM_APP) return DefWindowProcA( hwnd, msg, wp, lp );
    switch (wp)
    {
    case ARROW: SetCursor( now = LoadCursorA( NULL, (LPCSTR)IDC_ARROW ) ); break;
    case HAND: SetCursor( now = LoadCursorA( NULL, (LPCSTR)IDC_HAND ) ); break;
    case OWN: SetCursor( now = own_cursor() ); break;
    case NOTHING: SetCursor( now = NULL ); break;
    case NEW_OWN: DestroyCursor( old ); break;                      /* destroyed, and no other one is set */
    case HIDE: ShowWindow( hwnd, SW_HIDE ); break;
    case SHOW: ShowWindow( hwnd, SW_SHOWNA ); break;
    case CLOSE: DestroyWindow( hwnd ); SetTimer( 0, 0, 3000, NULL ); break;  /* the process lives a bit longer */
    case LEAVE: ExitProcess( 0 );
    }
    return 0;
}
static HWND child;
static HANDLE process;
static void start( HWND parent )
{
    char path[MAX_PATH], command[MAX_PATH + 32]; STARTUPINFOA si = { sizeof(si) }; PROCESS_INFORMATION pi; int i;
    GetModuleFileNameA( NULL, path, MAX_PATH );
    sprintf( command, "\"%s\" %lx", path, HandleToUlong( parent ) );
    if (!CreateProcessA( NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi )) exit( 2 );
    for (child = 0, i = 0; !child && i < 500; ++i) { pump( 20 ); child = FindWindowExA( parent, 0, "cursor-foreign-child", NULL ); }
    if (!child) { printf( "INVALID, no child window\n" ); exit( 3 ); }
    process = pi.hProcess; CloseHandle( pi.hThread );
}
static DWORD CALLBACK ask_thread( void *arg ) { DWORD_PTR r; return SendMessageTimeoutA( child, WM_APP, (WPARAM)arg, 0, 0, 3000, &r ) != 0; }
static void ask( int what )
{
    HANDLE thread = CreateThread( NULL, 0, ask_thread, (void *)(INT_PTR)what, 0, NULL );
    while (WaitForSingleObject( thread, 0 )) pump( 10 );
    CloseHandle( thread );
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
int main( int argc, char **argv )
{
    static const struct { int cursor, end; const char *name; } cases[] =
    {
        { ARROW, HIDE, "arrow, the child is hidden" }, { HAND, HIDE, "hand, hidden" }, { OWN, HIDE, "own, hidden" }, { NOTHING, HIDE, "nothing, hidden" },
        { ARROW, CLOSE, "arrow, closed" }, { OWN, CLOSE, "own, closed" }, { NOTHING, CLOSE, "nothing, closed" },
        { ARROW, LEAVE, "arrow, the process ends" }, { OWN, LEAVE, "own, the process ends" }, { NOTHING, LEAVE, "nothing, the process ends" },
        { OWN, NEW_OWN, "own, destroyed" },
    };
    WNDCLASSA class = { 0, DefWindowProcA }; HWND window, dialog; char name[80]; unsigned int i;
    class.hInstance = GetModuleHandleA( NULL ); class.hCursor = LoadCursorA( NULL, (LPCSTR)IDC_ARROW );
    class.hbrBackground = GetStockObject( WHITE_BRUSH ); class.lpszClassName = "cursor-foreign";
    RegisterClassA( &class );
    if (argc > 1)
    {
        HWND parent = (HWND)(UINT_PTR)strtoull( argv[1], NULL, 16 ); MSG msg; RECT rect;
        class.lpfnWndProc = child_proc; class.lpszClassName = "cursor-foreign-child"; class.hCursor = 0;
        class.hbrBackground = GetStockObject( GRAY_BRUSH );
        RegisterClassA( &class ); GetClientRect( parent, &rect );
        now = LoadCursorA( NULL, (LPCSTR)IDC_ARROW );
        CreateWindowExA( 0, "cursor-foreign-child", "", WS_CHILD | WS_VISIBLE, 0, 0, rect.right, rect.bottom, parent, 0, 0, 0 );
        while (GetMessageA( &msg, 0, 0, 0 ) && (msg.message != WM_TIMER || msg.hwnd)) DispatchMessageA( &msg );
        return 0;
    }
    window = CreateWindowExA( 0, "cursor-foreign", "cursor-foreign", WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0, 900, 700, 0, 0, 0, 0 );
    ShowWindow( window, SW_MAXIMIZE );
    look( "the program's own arrow" );
    start( window );
    look( "the arrow of the other process" );
    ask( HAND );
    look( "the hand of the other process" );
    for (i = 0; i < ARRAYSIZE(cases); ++i)
    {
        int again;
        for (again = 0; again < 2; ++again)
        {
            if (!IsWindow( child )) start( window );
            ask( SHOW ); ask( cases[i].cursor ); pump( 300 );
            if (again)      /* a dialog of the program is above it, and closes after it is gone */
            {
                dialog = CreateWindowExA( 0, "cursor-foreign", "dialog", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 0, 0, 900, 700, window, 0, 0, 0 );
                ShowWindow( dialog, SW_MAXIMIZE ); EnableWindow( window, FALSE ); pump( 400 );
            }
            ask( cases[i].end );
            if (cases[i].end == LEAVE) { WaitForSingleObject( process, 3000 ); pump( 100 ); }
            if (again) { EnableWindow( window, TRUE ); DestroyWindow( dialog ); }
            sprintf( name, "%s%s", cases[i].name, again ? " below a dialog" : "" );
            look( name );
        }
    }
    if (IsWindow( child )) ask( LEAVE );
    printf( "END\n" );
    return 0;
}
