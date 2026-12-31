/* A window of another process holds the mouse (SetCapture), and then it is hidden, disabled or gone. Who gets the mouse afterwards, and
 * which cursor is it? AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   capture-lost.exe        ends by itself. Moves the mouse and presses its left button over its own window: leave the mouse alone
 *
 * As in a program with a browser in its window: the child window belongs to the other process, and the two share their input. The child
 * takes the mouse when it is pressed and shows no cursor then, and it lets the mouse go when the button is released. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "../common/watchdog.h"
enum { NOTHING, HIDE_ITSELF, HIDDEN_BY_PARENT, CLOSED, PROCESS_ENDS, DISABLED, PARENT_DISABLED, DIALOG, DIALOG_DISABLED, PARENT_HIDDEN, REPARENTED, BELOW, COUNT };
static const char *names[] = { "nothing happens", "the child hides itself", "the parent hides the child", "the child is destroyed", "its process ends",
    "the child is disabled", "the parent is disabled", "the parent opens a dialog", "a dialog, and the parent is disabled", "the parent is hidden and shown",
    "the child gets another parent, hidden", "a sibling is put above the child" };
static int moves, setcursors;
static HWND window, child;
static HANDLE process;
static void pump( DWORD ms )
{
    DWORD start = GetTickCount(); MSG msg;
    do { while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg ); Sleep( 2 ); } while (GetTickCount() - start < ms);
}
static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_MOUSEMOVE || msg == WM_NCMOUSEMOVE) moves++;
    if (msg == WM_SETCURSOR && (HWND)wp != child) setcursors++;
    return DefWindowProcA( hwnd, msg, wp, lp );
}
static LRESULT CALLBACK child_proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    switch (msg)
    {
    case WM_SETCURSOR: return TRUE;                     /* it has set it itself */
    case WM_LBUTTONDOWN: SetCapture( hwnd ); SetCursor( NULL ); return 0;
    case WM_LBUTTONUP: ReleaseCapture(); return 0;
    case WM_APP:
        if (wp == HIDE_ITSELF) ShowWindow( hwnd, SW_HIDE );
        if (wp == CLOSED) DestroyWindow( hwnd );
        if (wp == PROCESS_ENDS) ExitProcess( 0 );
        return 0;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}
static DWORD CALLBACK ask_thread( void *arg ) { DWORD_PTR r; return SendMessageTimeoutA( child, WM_APP, (WPARAM)arg, 0, 0, 3000, &r ) != 0; }
static void ask( int what )
{
    HANDLE thread = CreateThread( NULL, 0, ask_thread, (void *)(INT_PTR)what, 0, NULL );
    while (WaitForSingleObject( thread, 0 )) pump( 5 );
    CloseHandle( thread );
}
static void mouse( DWORD flags, int x, int y )
{
    INPUT input = { INPUT_MOUSE };
    input.mi.dx = x * 65536 / GetSystemMetrics( SM_CXSCREEN ) + 1; input.mi.dy = y * 65536 / GetSystemMetrics( SM_CYSCREEN ) + 1;
    input.mi.dwFlags = flags | MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_MOVE;
    SendInput( 1, &input, sizeof(input) );
    pump( 60 );
}
static void state( const char *when )
{
    GUITHREADINFO info = { sizeof(info) }; CURSORINFO cursor = { sizeof(cursor) };
    GetGUIThreadInfo( GetCurrentThreadId(), &info ); GetCursorInfo( &cursor );
    printf( "    %-24s mouse held by %-12s cursor %-6s moves %d, WM_SETCURSOR %d\n", when, !info.hwndCapture ? "nobody" : info.hwndCapture == child ? "the child" : "another",
            !cursor.hCursor ? "none" : cursor.hCursor == LoadCursorA( NULL, (LPCSTR)IDC_ARROW ) ? "arrow" : "other", moves, setcursors );
    moves = setcursors = 0;
}
static void run( int what )
{
    char path[MAX_PATH], command[MAX_PATH + 32]; STARTUPINFOA si = { sizeof(si) }; PROCESS_INFORMATION pi; int i; HWND other = 0;
    window = CreateWindowExA( WS_EX_TOPMOST, "capture-lost", "capture-lost", WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_CLIPCHILDREN, 100, 100, 500, 400, 0, 0, 0, 0 );
    SetForegroundWindow( window );
    GetModuleFileNameA( NULL, path, MAX_PATH );
    sprintf( command, "\"%s\" %lx", path, HandleToUlong( window ) );
    printf( "%d %s\n", what, names[what] );
    if (!CreateProcessA( NULL, command, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi )) { printf( "    INVALID, no process\n" ); return; }
    process = pi.hProcess; CloseHandle( pi.hThread );
    for (child = 0, i = 0; !child && i < 250; ++i) { pump( 20 ); child = FindWindowExA( window, 0, "capture-lost-child", NULL ); }
    pump( 200 );
    mouse( 0, 300, 300 ); mouse( 0, 310, 300 );
    moves = setcursors = 0;
    mouse( MOUSEEVENTF_LEFTDOWN, 310, 300 );
    state( "pressed" );
    switch (what)
    {
    case HIDE_ITSELF: case CLOSED: case PROCESS_ENDS: ask( what ); break;
    case HIDDEN_BY_PARENT: ShowWindow( child, SW_HIDE ); break;
    case DISABLED: EnableWindow( child, FALSE ); break;
    case PARENT_DISABLED: EnableWindow( window, FALSE ); break;
    case DIALOG_DISABLED: EnableWindow( window, FALSE ); /* fall through */
    case DIALOG: other = CreateWindowExA( WS_EX_TOPMOST, "capture-lost", "dialog", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 100, 100, 500, 400, window, 0, 0, 0 ); break;
    case PARENT_HIDDEN: ShowWindow( window, SW_HIDE ); pump( 50 ); ShowWindow( window, SW_SHOW ); break;
    case REPARENTED: other = CreateWindowExA( 0, "capture-lost", "hidden", WS_OVERLAPPEDWINDOW, 0, 0, 300, 300, 0, 0, 0, 0 ); SetParent( child, other ); break;
    case BELOW: CreateWindowExA( 0, "capture-lost", "sibling", WS_CHILD | WS_VISIBLE, 0, 0, 500, 400, window, 0, 0, 0 ); SetWindowPos( child, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE ); break;
    }
    pump( 250 );
    state( "it has happened" );
    mouse( 0, 320, 300 ); mouse( 0, 330, 300 );
    state( "moved" );
    mouse( MOUSEEVENTF_LEFTUP, 330, 300 );
    mouse( 0, 340, 300 ); mouse( 0, 350, 300 );
    state( "released and moved" );
    if (what == DIALOG_DISABLED || what == PARENT_DISABLED) EnableWindow( window, TRUE );
    if (other && what != REPARENTED) DestroyWindow( other );
    pump( 150 );
    mouse( 0, 300, 310 ); mouse( 0, 310, 310 );
    state( "at the end" );
    TerminateProcess( process, 0 ); CloseHandle( process );
    pump( 100 );
    if (what == REPARENTED) DestroyWindow( other );
    DestroyWindow( window );
    pump( 100 );
}
int main( int argc, char **argv )
{
    WNDCLASSA class = { 0, proc }; int i, first = 0, last = COUNT - 1;
    class.hInstance = GetModuleHandleA( NULL ); class.hCursor = LoadCursorA( NULL, (LPCSTR)IDC_ARROW );
    class.hbrBackground = GetStockObject( WHITE_BRUSH ); class.lpszClassName = "capture-lost";
    RegisterClassA( &class );
    if (argc == 2)
    {
        HWND parent = ULongToHandle( strtoul( argv[1], NULL, 16 ) ); MSG msg; RECT rect;
        start_watchdog( 30 );
        class.lpfnWndProc = child_proc; class.lpszClassName = "capture-lost-child"; class.hCursor = 0; class.hbrBackground = GetStockObject( GRAY_BRUSH );
        RegisterClassA( &class ); GetClientRect( parent, &rect );
        CreateWindowExA( 0, "capture-lost-child", "", WS_CHILD | WS_VISIBLE, 0, 0, rect.right, rect.bottom, parent, 0, 0, 0 );
        while (GetMessageA( &msg, 0, 0, 0 )) DispatchMessageA( &msg );
        return 0;
    }
    start_watchdog( 60 );
    if (argc > 2) { first = atoi( argv[1] ); last = atoi( argv[2] ); }
    for (i = first; i <= last; ++i) { run( i ); fflush( stdout ); }
    printf( "END\n" );
    return 0;
}
