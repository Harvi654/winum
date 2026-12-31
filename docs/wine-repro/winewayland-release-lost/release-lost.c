/* A window goes away while a mouse button is pressed in it, as a dialog does that a double click closes. Is the release seen afterwards,
 * once, and not before the finger goes up? AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   release-lost.exe [FIRST LAST]        for release-lost.py, which moves the mouse, presses it and answers with a line
 *
 * Every process counts what its windows get in shared memory. A case is right if each press has one release, none comes while the button is
 * still pressed, the button is held for the programs as long as it is pressed, and not afterwards. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "../common/watchdog.h"
enum { STAYS, DESTROYED, HIDDEN, SECOND_PRESS, TAKES_THE_MOUSE, OTHER_BELOW, NOTHING_BELOW, RIGHT_BUTTON, LATER, QUICK, TWO_WINDOWS, OTHER_TWO_BUTTONS, BOTH, COUNT };
static const char *names[] = { "the window stays", "destroyed when pressed", "hidden when pressed", "destroyed by the second press", "destroyed, the one below takes the mouse",
    "destroyed, another process below", "destroyed, nothing below", "destroyed by the right button", "destroyed 200 ms after the press",
    "destroyed, and released at once", "destroyed, and the one below it 100 ms later", "another process below, two buttons",
    "destroyed together with the one below it" };
enum { DIALOG, BELOW, OTHER, PLACES };
static struct shared { LONG pressed; struct { LONG downs[2], ups[2], early, held_moves; } places[PLACES]; } *shared;
static HWND window, dialog, second;
static int what, presses, other;
static int place_of( HWND hwnd ) { return other ? OTHER : hwnd == dialog ? DIALOG : BELOW; }
static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    int place = place_of( hwnd ), right = msg == WM_RBUTTONUP || msg == WM_RBUTTONDOWN || msg == WM_RBUTTONDBLCLK;
    switch (msg)
    {
    case WM_MOUSEMOVE: if (place != DIALOG && (wp & (MK_LBUTTON | MK_RBUTTON))) InterlockedIncrement( &shared->places[place].held_moves ); break;
    case WM_LBUTTONUP: case WM_RBUTTONUP:
        InterlockedIncrement( &shared->places[place].ups[right] );
        if (shared->pressed & (1 << right)) InterlockedIncrement( &shared->places[place].early );
        if (GetCapture() == hwnd) ReleaseCapture();
        break;
    case WM_TIMER: KillTimer( hwnd, 1 ); DestroyWindow( hwnd ); return 0;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK:
        InterlockedIncrement( &shared->places[place].downs[right] );
        if (place != DIALOG) break;
        presses++;
        if (what == HIDDEN) ShowWindow( hwnd, SW_HIDE );
        else if (what == LATER) SetTimer( hwnd, 1, 200, NULL );
        else if (what != STAYS && (what != SECOND_PRESS || presses == 2)) DestroyWindow( hwnd );
        if (what == TAKES_THE_MOUSE) SetCapture( window );
        if (what == BOTH) DestroyWindow( second );
        if (what == TWO_WINDOWS) SetTimer( second, 1, 100, NULL );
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
/* pressed is set after the press and cleared before the release, so nothing that comes in time is called early */
static void press( int button )
{
    char text[16]; sprintf( text, "PRESS %d", button );
    step( text ); InterlockedOr( &shared->pressed, button == 3 ? 2 : 1 );
}
static void release( int button )
{
    char text[16]; sprintf( text, "RELEASE %d", button );
    InterlockedAnd( &shared->pressed, button == 3 ? ~2 : ~1 ); step( text );
}
static BOOL held( void ) { return ((GetAsyncKeyState( VK_LBUTTON ) | GetAsyncKeyState( VK_RBUTTON )) & 0x8000) != 0; }
int main( int argc, char **argv )
{
    WNDCLASSA class = { CS_DBLCLKS, proc }; int first = 0, last = COUNT - 1, bad = 0; MSG msg; char path[MAX_PATH], command[MAX_PATH + 16];
    int width = GetSystemMetrics( SM_CXSCREEN ), height = GetSystemMetrics( SM_CYSCREEN );
    HANDLE mapping = CreateFileMappingA( INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, sizeof(*shared), "release-lost-counts" );
    shared = MapViewOfFile( mapping, FILE_MAP_WRITE, 0, 0, sizeof(*shared) );
    if (!shared) { printf( "INVALID no shared memory\n" ); return 2; }
    class.hInstance = GetModuleHandleA( NULL ); class.hCursor = LoadCursorA( NULL, (LPCSTR)IDC_ARROW ); class.hbrBackground = GetStockObject( WHITE_BRUSH ); class.lpszClassName = "release-lost";
    RegisterClassA( &class );
    if (argc == 2)
    {
        other = 1; start_watchdog( 12 );
        CreateWindowExA( 0, "release-lost", "another process", WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_MAXIMIZE, 0, 0, width, height, 0, 0, 0, 0 );
        while (GetMessageA( &msg, 0, 0, 0 )) DispatchMessageA( &msg );
        return 0;
    }
    start_watchdog( 70 );
    answered = CreateEventA( NULL, FALSE, FALSE, NULL ); CloseHandle( CreateThread( NULL, 0, reader, NULL, 0, NULL ) );
    if (argc > 2) { first = atoi( argv[1] ); last = atoi( argv[2] ); }
    printf( "CASES %d\n", last - first + 1 );
    for (what = first; what <= last; ++what)
    {
        STARTUPINFOA si = { sizeof(si) }; PROCESS_INFORMATION pi = { 0 }; BOOL with_other = what == OTHER_BELOW || what == OTHER_TWO_BUTTONS, alone = with_other || what == NOTHING_BELOW;
        BOOL was_held, after_release, after_move; int button = what == RIGHT_BUTTON ? 3 : 1, i, downs = 0, ups = 0, early = 0, balanced = 1; const char *verdict;
        window = CreateWindowExA( 0, "release-lost", "below", WS_OVERLAPPEDWINDOW | WS_MAXIMIZE | (alone ? 0 : WS_VISIBLE), 0, 0, width, height, 0, 0, 0, 0 );
        if (with_other)
        {
            GetModuleFileNameA( NULL, path, MAX_PATH ); sprintf( command, "\"%s\" other", path );
            CreateProcessA( NULL, command, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi ); pump( 1500 );
        }
        pump( 300 );
        second = what == TWO_WINDOWS || what == BOTH ? CreateWindowExA( 0, "release-lost", "second", WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE, width / 6, height / 6, width * 2 / 3, height * 2 / 3, window, 0, 0, 0 ) : 0;
        dialog = CreateWindowExA( 0, "release-lost", "dialog", WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE, width / 6, height / 6, width * 2 / 3, height * 2 / 3, alone ? 0 : window, 0, 0, 0 );
        SetForegroundWindow( dialog ); pump( 400 );
        step( "MOVE" ); presses = 0; memset( shared, 0, sizeof(*shared) );
        if (what == SECOND_PRESS) { press( 1 ); release( 1 ); }
        if (what == QUICK) { step( "CLICK 1" ); was_held = TRUE; }
        else
        {
            press( button ); pump( 250 ); was_held = held();
            if (what == OTHER_TWO_BUTTONS) { press( 3 ); release( 3 ); }
            release( button );
        }
        after_release = held();
        step( "MOVE" ); step( "MOVE" ); after_move = held();
        for (i = 0; i < PLACES; i++) { downs += shared->places[i].downs[0] + shared->places[i].downs[1]; ups += shared->places[i].ups[0] + shared->places[i].ups[1]; early += shared->places[i].early; }
        for (i = 0; i < 2; i++) balanced &= shared->places[0].downs[i] + shared->places[1].downs[i] + shared->places[2].downs[i] == shared->places[0].ups[i] + shared->places[1].ups[i] + shared->places[2].ups[i];
        verdict = !presses ? "INVALID" : balanced && was_held && !early && !after_move ? "PASS" : "FAIL"; bad += *verdict != 'P';
        printf( "CASE %d %s %-44s down %d up %d (dialog %ld, below %ld, other process %ld) early %d; held while pressed %d, released %d, moved %d; mouse %s\n", what, verdict, names[what],
                downs, ups, shared->places[0].ups[0] + shared->places[0].ups[1], shared->places[1].ups[0] + shared->places[1].ups[1], shared->places[2].ups[0] + shared->places[2].ups[1],
                early, was_held, after_release, after_move, GetCapture() ? "held by a window" : "free" );
        fflush( stdout );
        ReleaseCapture(); step( "PRESS 1" ); step( "RELEASE 1" );   /* the state is clean for the next case */
        if (IsWindow( dialog )) DestroyWindow( dialog );
        if (IsWindow( second )) DestroyWindow( second );
        DestroyWindow( window ); dialog = 0;
        if (pi.hProcess) { TerminateProcess( pi.hProcess, 0 ); CloseHandle( pi.hProcess ); CloseHandle( pi.hThread ); }
        pump( 200 );
    }
    printf( "END\n" );
    return bad ? 1 : 0;
}
