/* Which windows lie under the cursor. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   under-cursor.exe [SECONDS [DELAY [PROCESS]]]
 *
 * Looks 50 times a second at the visible windows that contain the cursor, from the top down to the first one that is an ordinary window, and
 * counts how long each such pile was there. For each window: class, size, WS_EX_LAYERED with how it was made, WS_EX_TRANSPARENT, its region.
 * For a window with a shape also what is next in the order, visible or not, because Wine 11.23 looks at that one if the point is outside of the region:
 * its class, whether it is the owner, and whether it belongs to the same thread.
 * PROCESS: only piles with a window of this Windows process at the top. Without it all are counted. No titles, texts or contents.
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct { char text[1200]; int count; double longest; } piles[400];
static int pile_count;
static char current[1200];
static POINT pt;
static DWORD only_process, top_process;

static BOOL CALLBACK look( HWND hwnd, LPARAM lparam )
{
    LONG style = GetWindowLongW( hwnd, GWL_STYLE ), ex = GetWindowLongW( hwnd, GWL_EXSTYLE );
    char name[80] = "", kind[60] = "", shape[40] = "", after[160] = "", line[500];
    DWORD process, flags, thread;
    HWND next;
    BYTE alpha;
    COLORREF key;
    RECT rect;
    HRGN region;
    int type, plain;

    (void)lparam;
    if (!(style & WS_VISIBLE) || (style & WS_MINIMIZE) || !GetWindowRect( hwnd, &rect ) || !PtInRect( &rect, pt )) return TRUE;
    GetClassNameA( hwnd, name, sizeof(name) );
    thread = GetWindowThreadProcessId( hwnd, &process );
    if (!top_process) top_process = process;
    if (ex & WS_EX_LAYERED)
    {
        if (!GetLayeredWindowAttributes( hwnd, &key, &alpha, &flags )) strcpy( kind, " layered(per pixel)" );
        else if (flags & LWA_COLORKEY) sprintf( kind, " layered(color key, alpha %d)", flags & LWA_ALPHA ? alpha : 255 );
        else sprintf( kind, " layered(alpha %d)", alpha );
    }
    region = CreateRectRgn( 0, 0, 0, 0 );
    if ((type = GetWindowRgn( hwnd, region )) != ERROR)
        sprintf( shape, " region(%s, cursor is %s)", type == SIMPLEREGION ? "one part" : type == NULLREGION ? "empty" : "many parts",
                 PtInRegion( region, pt.x - rect.left, pt.y - rect.top ) ? "in it" : "outside" );
    DeleteObject( region );
    plain = !(ex & (WS_EX_LAYERED | WS_EX_TRANSPARENT)) && type == ERROR;
    if (!plain && (next = GetWindow( hwnd, GW_HWNDNEXT )))
    {
        char next_name[80] = "";
        GetClassNameA( next, next_name, sizeof(next_name) );
        sprintf( after, "\n         next: %s%s%s%s", next_name, IsWindowVisible( next ) ? "" : " hidden", next == GetWindow( hwnd, GW_OWNER ) ? ", the owner" : ", not the owner",
                 GetWindowThreadProcessId( next, NULL ) == thread ? "" : ", another thread" );
    }
    sprintf( line, "      %s %ldx%ld%s%s%s%s%s\n", name, rect.right - rect.left, rect.bottom - rect.top, kind, ex & WS_EX_TRANSPARENT ? " transparent" : "",
             shape, style & WS_DISABLED ? " disabled" : "", after );
    if (strlen( current ) + strlen( line ) + 1 < sizeof(current)) strcat( current, line );
    return !plain;
}

static int by_count( const void *a, const void *b )
{
    return piles[*(const int *)b].count - piles[*(const int *)a].count;
}

int main( int argc, char **argv )
{
    int seconds = argc > 1 ? atoi( argv[1] ) : 15, delay = argc > 2 ? atoi( argv[2] ) : 10, i, total = 0, other = 0, last = -1, order[400];
    BOOL (WINAPI *set_context)( HANDLE ) = (void *)GetProcAddress( GetModuleHandleA( "user32" ), "SetProcessDpiAwarenessContext" );
    DWORD end, since = 0;

    if (argc > 3) only_process = strtoul( argv[3], 0, 0 );
    if (set_context) set_context( (HANDLE)-4 );
    for (i = delay; i > 0; i--) { printf( "%d ", i ); fflush( stdout ); Sleep( 1000 ); }
    printf( "\nNow draw.\n" );
    fflush( stdout );
    for (end = GetTickCount() + seconds * 1000; (int)(end - GetTickCount()) > 0; Sleep( 20 ), total++)
    {
        GetCursorPos( &pt );
        current[0] = 0;
        top_process = 0;
        EnumWindows( look, 0 );
        if (only_process && top_process != only_process) { other++; last = -1; continue; }
        for (i = 0; i < pile_count && strcmp( piles[i].text, current ); i++) ;
        if (i == pile_count)
        {
            if (pile_count == 400) continue;
            strcpy( piles[pile_count++].text, current );
        }
        piles[i].count++;
        if (i != last) since = GetTickCount();
        if ((GetTickCount() - since) / 1000.0 > piles[i].longest) piles[i].longest = (GetTickCount() - since) / 1000.0;
        last = i;
    }
    for (i = 0; i < pile_count; i++) order[i] = i;
    qsort( order, pile_count, sizeof(*order), by_count );
    printf( "Done. %d looks, %d of them at other processes, %d different piles, from the top down:\n", total, other, pile_count );
    for (i = 0; i < pile_count && i < 12; i++)
        printf( "  %d%% of the time, longest %.1f s\n%s", piles[order[i]].count * 100 / total, piles[order[i]].longest, piles[order[i]].text );
    return 0;
}
