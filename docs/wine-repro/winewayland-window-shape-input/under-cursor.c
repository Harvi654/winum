/* Which windows lie under the cursor. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   under-cursor.exe [SECONDS [DELAY]]
 *
 * Looks 50 times a second at the visible windows that contain the cursor, from the top down to the first one that is an ordinary window, and
 * counts how long each such pile was there. For each window: class, size, WS_EX_LAYERED with how it was made, WS_EX_TRANSPARENT, its region.
 * No titles, texts or contents.
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct { char text[1200]; int count; double longest; } piles[400];
static int pile_count;
static char current[1200];
static POINT pt;

static BOOL CALLBACK look( HWND hwnd, LPARAM lparam )
{
    LONG style = GetWindowLongW( hwnd, GWL_STYLE ), ex = GetWindowLongW( hwnd, GWL_EXSTYLE );
    char name[80] = "", kind[60] = "", shape[40] = "", line[300];
    DWORD process, flags;
    BYTE alpha;
    COLORREF key;
    RECT rect;
    HRGN region;
    int type, plain;

    (void)lparam;
    if (!(style & WS_VISIBLE) || (style & WS_MINIMIZE) || !GetWindowRect( hwnd, &rect ) || !PtInRect( &rect, pt )) return TRUE;
    GetClassNameA( hwnd, name, sizeof(name) );
    GetWindowThreadProcessId( hwnd, &process );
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
    sprintf( line, "      %s %ldx%ld%s%s%s%s\n", name, rect.right - rect.left, rect.bottom - rect.top, kind, ex & WS_EX_TRANSPARENT ? " transparent" : "",
             shape, style & WS_DISABLED ? " disabled" : "" );
    if (strlen( current ) + strlen( line ) + 1 < sizeof(current)) strcat( current, line );
    plain = !(ex & (WS_EX_LAYERED | WS_EX_TRANSPARENT)) && type == ERROR;
    return !plain;
}

static int by_count( const void *a, const void *b )
{
    return piles[*(const int *)b].count - piles[*(const int *)a].count;
}

int main( int argc, char **argv )
{
    int seconds = argc > 1 ? atoi( argv[1] ) : 15, delay = argc > 2 ? atoi( argv[2] ) : 10, i, total = 0, last = -1, order[400];
    BOOL (WINAPI *set_context)( HANDLE ) = (void *)GetProcAddress( GetModuleHandleA( "user32" ), "SetProcessDpiAwarenessContext" );
    DWORD end, since = 0;

    if (set_context) set_context( (HANDLE)-4 );
    for (i = delay; i > 0; i--) { printf( "%d ", i ); fflush( stdout ); Sleep( 1000 ); }
    printf( "\nNow draw.\n" );
    fflush( stdout );
    for (end = GetTickCount() + seconds * 1000; (int)(end - GetTickCount()) > 0; Sleep( 20 ), total++)
    {
        GetCursorPos( &pt );
        current[0] = 0;
        EnumWindows( look, 0 );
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
    printf( "Done. %d looks, %d different piles, from the top down:\n", total, pile_count );
    for (i = 0; i < pile_count && i < 12; i++)
        printf( "  %d%% of the time, longest %.1f s\n%s", piles[order[i]].count * 100 / total, piles[order[i]].longest, piles[order[i]].text );
    return 0;
}
