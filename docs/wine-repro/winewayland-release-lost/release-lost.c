/* A window goes away while a mouse button is pressed in it, as a dialog does that a double click closes. Is the release seen afterwards?
 * AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   release-lost.exe [FIRST LAST]        for release-lost.py, which moves the mouse, presses it and answers with a line */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "../common/watchdog.h"
enum { STAYS, DESTROYED, HIDDEN, SECOND_PRESS, TAKES_THE_MOUSE, OTHER_BELOW, NOTHING_BELOW, RIGHT_BUTTON, LATER, COUNT };
static const char *names[] = { "the window stays", "destroyed when pressed", "hidden when pressed", "destroyed by the second press", "destroyed, the one below takes the mouse",
    "destroyed, another process below", "destroyed, nothing below", "destroyed by the right button", "destroyed 200 ms after the press" };
static HWND window, dialog;
static int what, presses, ups[2], downs[2], held_moves;
static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    int below = hwnd != dialog;
    switch (msg)
    {
    case WM_MOUSEMOVE: if (below && (wp & (MK_LBUTTON | MK_RBUTTON))) held_moves++; break;
    case WM_LBUTTONUP: case WM_RBUTTONUP: ups[below]++; if (GetCapture() == hwnd) ReleaseCapture(); break;
    case WM_TIMER: KillTimer( hwnd, 1 ); DestroyWindow( hwnd ); return 0;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_RBUTTONDOWN:
        downs[below]++;
        if (below) break;
        presses++;
        if (what == HIDDEN) ShowWindow( hwnd, SW_HIDE );
        else if (what == LATER) SetTimer( hwnd, 1, 200, NULL );
        else if (what != STAYS && (what != SECOND_PRESS || presses == 2)) DestroyWindow( hwnd );
        if (what == TAKES_THE_MOUSE) SetCapture( window );
        return 0;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}
static HANDLE answered;
static DWORD CALLBACK reader( void *arg ) { char line[16]; while (fgets( line, sizeof(line), stdin )) SetEvent( answered ); return 0; }
static void pump( DWORD ms )
{
    DWORD start = GetTickCount(); MSG msg;
    do { while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg ); Sleep( 2 ); } while (GetTickCount() - start < ms);
}
static void step( const char *text )
{
    printf( "%s\n", text ); fflush( stdout );
    while (WaitForSingleObject( answered, 0 )) pump( 5 );
    pump( 100 );
}
static const char *button( void ) { return (GetAsyncKeyState( VK_LBUTTON ) | GetAsyncKeyState( VK_RBUTTON )) & 0x8000 ? "HELD" : "up"; }
int main( int argc, char **argv )
{
    WNDCLASSA class = { CS_DBLCLKS, proc }; int first = 0, last = COUNT - 1; MSG msg; char text[64], path[MAX_PATH], command[MAX_PATH + 16];
    int width = GetSystemMetrics( SM_CXSCREEN ), height = GetSystemMetrics( SM_CYSCREEN );
    class.hInstance = GetModuleHandleA( NULL ); class.hCursor = LoadCursorA( NULL, (LPCSTR)IDC_ARROW ); class.hbrBackground = GetStockObject( WHITE_BRUSH ); class.lpszClassName = "release-lost";
    RegisterClassA( &class );
    if (argc == 2)
    {
        start_watchdog( 10 );
        CreateWindowExA( 0, "release-lost", "another process", WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_MAXIMIZE, 0, 0, width, height, 0, 0, 0, 0 );
        while (GetMessageA( &msg, 0, 0, 0 )) DispatchMessageA( &msg );
        return 0;
    }
    start_watchdog( 60 );
    answered = CreateEventA( NULL, FALSE, FALSE, NULL ); CloseHandle( CreateThread( NULL, 0, reader, NULL, 0, NULL ) );
    if (argc > 2) { first = atoi( argv[1] ); last = atoi( argv[2] ); }
    for (what = first; what <= last; ++what)
    {
        STARTUPINFOA si = { sizeof(si) }; PROCESS_INFORMATION pi = { 0 }; const char *pressed, *released;
        window = CreateWindowExA( 0, "release-lost", "below", WS_OVERLAPPEDWINDOW | WS_MAXIMIZE | (what == OTHER_BELOW || what == NOTHING_BELOW ? 0 : WS_VISIBLE), 0, 0, width, height, 0, 0, 0, 0 );
        if (what == OTHER_BELOW)
        {
            GetModuleFileNameA( NULL, path, MAX_PATH ); sprintf( command, "\"%s\" other", path );
            CreateProcessA( NULL, command, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi ); pump( 1500 );
        }
        pump( 300 );
        dialog = CreateWindowExA( 0, "release-lost", "dialog", WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE, width / 6, height / 6, width * 2 / 3, height * 2 / 3, what == OTHER_BELOW || what == NOTHING_BELOW ? 0 : window, 0, 0, 0 );
        SetForegroundWindow( dialog ); pump( 400 );
        presses = ups[0] = ups[1] = downs[0] = downs[1] = held_moves = 0;
        step( "MOVE" );
        if (what == SECOND_PRESS) { step( "PRESS" ); step( "RELEASE" ); }
        step( what == RIGHT_BUTTON ? "PRESS 3" : "PRESS" ); pump( 250 ); pressed = button();
        step( what == RIGHT_BUTTON ? "RELEASE 3" : "RELEASE" ); released = button(); held_moves = 0;
        step( "MOVE" ); step( "MOVE" );
        sprintf( text, "%s", GetCapture() ? "HELD by a window" : "free" );
        printf( "CASE %d %-42s presses %d; button while pressed %-5s released %-5s moved %-5s releases: dialog %d, below %d; moves with a button %d, mouse %s\n", what, names[what], presses,
                pressed, released, button(), ups[0], ups[1], held_moves, text );
        fflush( stdout );
        ReleaseCapture(); step( "PRESS" ); step( "RELEASE" );   /* the state is clean for the next case */
        if (IsWindow( dialog )) DestroyWindow( dialog );
        DestroyWindow( window ); dialog = 0;
        if (pi.hProcess) { TerminateProcess( pi.hProcess, 0 ); CloseHandle( pi.hProcess ); CloseHandle( pi.hThread ); }
        pump( 200 );
    }
    printf( "END\n" );
    return 0;
}
