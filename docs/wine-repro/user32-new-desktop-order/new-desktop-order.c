/* Who is between two new windows of a new desktop?
 * The calls are those of test_shell_window_thread() in user32/tests/win.c up to its line 1791.
 * new-desktop-order.exe [ROUNDS]: each round has a desktop of its own, so its own explorer.exe.
 * Original AI-assisted (Claude), LGPL-2.1-or-later. */
#include <windows.h>
#include <psapi.h>
#include <stdio.h>
static int n, late;
static HWND seen[64]; static int ns;
static BOOL CALLBACK en( HWND w, LPARAM first )
{
    int i; for (i = 0; i < ns; i++) if (seen[i] == w) return TRUE;
    if (ns < 64) seen[ns++] = w;
    if (!first) { char c[64] = ""; GetClassNameA( w, c, 64 ); printf( "  later: class %s\n", c ); late++; }
    return TRUE;
}
static void who( HWND w )
{
    char c[64] = "", p[MAX_PATH] = ""; DWORD pid = 0, t = GetWindowThreadProcessId( w, &pid );
    HANDLE h = OpenProcess( PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, 0, pid );
    GetClassNameA( w, c, 64 ); if (h) { GetProcessImageFileNameA( h, p, MAX_PATH ); CloseHandle( h ); }
    printf( "  between: class %s, %s, %s\n", c, strrchr( p, '\\' ) ? strrchr( p, '\\' ) + 1 : p, pid == GetCurrentProcessId() ? (t == GetCurrentThreadId() ? "own thread" : "own process") : "other process" );
}
static DWORD WINAPI thread( void *d )
{
    HWND a, b, w; HINSTANCE i = GetModuleHandleA( 0 );
    BOOL (WINAPI *shell)( HWND ) = (void *)GetProcAddress( GetModuleHandleA( "user32" ), "SetShellWindow" );
    SetThreadDesktop( d );
    a = CreateWindowExA( 0, "#32770", "1", WS_OVERLAPPEDWINDOW, 100, 100, 300, 200, 0, 0, i, 0 );
    shell( a ); DestroyWindow( a );
    shell( CreateWindowExA( WS_EX_TOPMOST, "#32770", "2", WS_OVERLAPPEDWINDOW, 150, 250, 300, 200, 0, 0, i, 0 ));
    a = CreateWindowExA( 0, "#32770", "3", WS_OVERLAPPEDWINDOW, 200, 400, 300, 200, 0, 0, i, 0 );
    b = CreateWindowExA( 0, "#32770", "4", WS_OVERLAPPEDWINDOW, 250, 500, 300, 200, 0, 0, i, 0 );
    if ((w = GetWindow( b, GW_HWNDNEXT )) != a) { n++; who( w ); }
    ns = 0; EnumDesktopWindows( d, en, 1 ); Sleep( 400 ); EnumDesktopWindows( d, en, 0 );
    return 0;
}
int main( int c, char **v )
{
    int k, max = c > 1 ? atoi( v[1] ) : 40; char name[32];
    for (k = 0; k < max; k++)
    {
        HDESK d; HANDLE t;
        sprintf( name, "order%d", k );
        d = CreateDesktopA( name, 0, 0, 0, GENERIC_ALL, 0 );
        t = CreateThread( 0, 0, thread, d, 0, 0 ); WaitForSingleObject( t, 20000 ); CloseHandle( t ); CloseDesktop( d );
    }
    printf( "windows that came later: %d\n", late ); printf( "%d of %d with a window between\n", n, max );
    return 0;
}
