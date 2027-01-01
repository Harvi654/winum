/* With which width does a toolbar with TBSTYLE_WRAPABLE wrap: that of its client area, of the client area of its parent, or of the window of
 * its parent? wrap-parent.exe [5|6]
 * 14 buttons of 23 in a toolbar whose parent has a frame of another kind each time. The window of the parent is 170 to 215 wide, a new one for
 * each width, and after each step the buttons of the first row are counted. A line:
 *   PARENT BAR STEP: client area of the parent, width of the toolbar and its client area, all for a window of 200 | N from W ...
 * "8 from 184" means: 8 buttons in the first row since the window is 184 wide. 8 * 23 = 184, so it is the width of the window that counts there.
 * Nothing is shown, and the mode of the screen isn't touched. Measures, has no expected values.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../common/watchdog.h"

enum { FIRST = 170, LAST = 215, STEPS = 10 };

static const struct { const char *name; DWORD style, ex_style; BOOL margins, nested; } parents[] =
{
    {"popup", WS_POPUP}, {"overlapped", WS_OVERLAPPEDWINDOW}, {"clientedge", WS_POPUP, WS_EX_CLIENTEDGE},
    {"scrollbar", WS_POPUP | WS_VSCROLL}, {"margins-30-10", WS_POPUP, 0, TRUE}, {"child-border", WS_CHILD | WS_BORDER, 0, FALSE, TRUE},
};
static const struct { const char *name; DWORD style; BOOL style_later; } bars[] =
{
    {"wrapable", TBSTYLE_WRAPABLE}, {"wrapable-later", 0, TRUE}, {"border", TBSTYLE_WRAPABLE | WS_BORDER},
    {"noresize", TBSTYLE_WRAPABLE | CCS_NORESIZE}, {"noresize-noalign", TBSTYLE_WRAPABLE | CCS_NORESIZE | CCS_NOPARENTALIGN},
    {"noalign", TBSTYLE_WRAPABLE | CCS_NOPARENTALIGN}, {"vertical-style", TBSTYLE_WRAPABLE | CCS_VERT},
};
static const char *const steps[STEPS] =
{
    "created, 12 buttons", "TB_AUTOSIZE", "one more button", "WM_SIZE", "TB_SETSTYLE off, on", "TB_DELETEBUTTON", "TB_SETBUTTONSIZE", "20 narrower",
    "one more button", "TB_AUTOSIZE",
};

static BOOL margins;

static LRESULT CALLBACK parent_proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_NCCALCSIZE && margins)
    {
        RECT *r = (RECT *)lp;
        r->left += 30;
        r->right -= 10;
        return 0;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

static void add( HWND bar, int count )
{
    while (count--)
    {
        TBBUTTON b = {0, 10, TBSTATE_ENABLED, BTNS_BUTTON, {0}, 0, -1};
        SendMessageA( bar, TB_ADDBUTTONSA, 1, (LPARAM)&b );
    }
}

static int first_row( HWND bar )
{
    int i, count = SendMessageA( bar, TB_BUTTONCOUNT, 0, 0 );
    RECT first, r;

    SendMessageA( bar, TB_GETITEMRECT, 0, (LPARAM)&first );
    for (i = 1; i < count; i++)
    {
        SendMessageA( bar, TB_GETITEMRECT, i, (LPARAM)&r );
        if (r.top != first.top) break;
    }
    return i;
}

static void measure( int p, int b )
{
    static int rows[STEPS][LAST - FIRST + 1];
    int width, step, client[STEPS], bar_width[STEPS], bar_client[STEPS];
    HMODULE module = GetModuleHandleA( 0 );

    for (width = FIRST; width <= LAST; width++)
    {
        HWND outer = 0, parent, bar;
        DWORD style;
        RECT r;

        margins = FALSE;
        if (parents[p].nested) outer = CreateWindowExA( 0, "wrap-parent", "", WS_OVERLAPPEDWINDOW, 0, 0, 500, 400, 0, 0, module, 0 );
        margins = parents[p].margins;
        parent = CreateWindowExA( parents[p].ex_style, "wrap-parent", "", parents[p].style, 0, 0, width, 300, outer, 0, module, 0 );
        GetClientRect( parent, &r );
        bar = CreateWindowExA( 0, TOOLBARCLASSNAMEA, NULL, WS_CHILD | WS_VISIBLE | bars[b].style, 0, 0, r.right - 5, 40, parent, (HMENU)5, module, NULL );
        SendMessageA( bar, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0 );
        if (bars[b].style_later) SetWindowLongA( bar, GWL_STYLE, GetWindowLongA( bar, GWL_STYLE ) | TBSTYLE_WRAPABLE );
        for (step = 0; step < STEPS; step++)
        {
            switch (step)
            {
            case 0: add( bar, 12 ); break;
            case 1: case 9: SendMessageA( bar, TB_AUTOSIZE, 0, 0 ); break;
            case 2: case 8: add( bar, 1 ); break;
            case 3: SendMessageA( bar, WM_SIZE, 0, 0 ); break;
            case 4:
                style = SendMessageA( bar, TB_GETSTYLE, 0, 0 );
                SendMessageA( bar, TB_SETSTYLE, 0, style & ~TBSTYLE_WRAPABLE );
                SendMessageA( bar, TB_SETSTYLE, 0, style );
                break;
            case 5: SendMessageA( bar, TB_DELETEBUTTON, 0, 0 ); break;
            case 6: SendMessageA( bar, TB_SETBUTTONSIZE, 0, MAKELONG( 23, 30 )); break;
            case 7:
                GetWindowRect( bar, &r );
                SetWindowPos( bar, 0, 0, 0, r.right - r.left - 20, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
                break;
            }
            rows[step][width - FIRST] = first_row( bar );
            if (width == 200)
            {
                GetClientRect( parent, &r ); client[step] = r.right;
                GetWindowRect( bar, &r ); bar_width[step] = r.right - r.left;
                GetClientRect( bar, &r ); bar_client[step] = r.right;
            }
        }
        if (width == 200 && LOWORD( SendMessageA( bar, TB_GETBUTTONSIZE, 0, 0 )) != 23) printf( "INVALID, a button isn't 23 wide\n" );
        DestroyWindow( outer ? outer : parent );
    }
    for (step = 0; step < STEPS; step++)
    {
        printf( "%s %s %d %s: client %d, toolbar %d, its client %d |", parents[p].name, bars[b].name, step, steps[step], client[step],
                bar_width[step], bar_client[step] );
        for (width = FIRST; width <= LAST; width++)
            if (width == FIRST || rows[step][width - FIRST] != rows[step][width - FIRST - 1]) printf( " %d from %d", rows[step][width - FIRST], width );
        printf( "\n" );
    }
}

int main( int argc, char **argv )
{
    static const char manifest[] = "<assembly xmlns=\"urn:schemas-microsoft-com:asm.v1\" manifestVersion=\"1.0\"><dependency><dependentAssembly>"
        "<assemblyIdentity type=\"win32\" name=\"Microsoft.Windows.Common-Controls\" version=\"6.0.0.0\" processorArchitecture=\"*\" "
        "publicKeyToken=\"6595b64144ccf1df\" language=\"*\"/></dependentAssembly></dependency></assembly>";
    WNDCLASSA wc = {0, parent_proc, 0, 0, GetModuleHandleA( 0 ), 0, 0, 0, 0, "wrap-parent"};
    INITCOMMONCONTROLSEX init = {sizeof(init), ICC_BAR_CLASSES};
    BOOL (WINAPI *init_controls)( const INITCOMMONCONTROLSEX * );
    int version = argc > 1 ? atoi( argv[1] ) : 5, p, b;

    setvbuf( stdout, NULL, _IONBF, 0 );
    start_watchdog( 90 );
    if (version == 6)
    {
        char dir[MAX_PATH], path[MAX_PATH];
        ACTCTXA ctx = {sizeof(ctx)};
        ULONG_PTR cookie;
        HANDLE file, handle;
        DWORD written;

        GetTempPathA( sizeof(dir), dir );
        GetTempFileNameA( dir, "wrp", 0, path );
        file = CreateFileA( path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, 0 );
        WriteFile( file, manifest, sizeof(manifest) - 1, &written, NULL );
        CloseHandle( file );
        ctx.lpSource = path;
        handle = CreateActCtxA( &ctx );
        DeleteFileA( path );
        if (handle == INVALID_HANDLE_VALUE || !ActivateActCtx( handle, &cookie )) { printf( "INVALID, no context %lu\n", GetLastError() ); return 1; }
    }
    init_controls = (void *)GetProcAddress( LoadLibraryA( "comctl32.dll" ), "InitCommonControlsEx" );
    init_controls( &init );
    RegisterClassA( &wc );
    for (b = 0; b < (int)(sizeof(bars) / sizeof(bars[0])); b++)
        for (p = 0; p < (int)(sizeof(parents) / sizeof(parents[0])); p++) measure( p, b );
    printf( "DONE\n" );
    return 0;
}
