/* How far may the last button of a row reach over the end of a toolbar with TBSTYLE_WRAPABLE?
 * wrap-width.exe [5|6] runs every case in a process of its own, as some toolbars don't come back on Windows.
 * For each case the width goes from 150 to 30 in steps of one, with a new toolbar each time. A line is a range of widths with the same rows:
 *   WIDTH to WIDTH: the buttons after which a row ends | the right edge of the last button of each row
 * Measures, has no expected values. AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* b button, h hidden button, s separator, S separator of 20, a autosize with a text, t button with a text, w button with a width of 40,
 * d button with an arrow, A autosize without a text */
static const struct wrap_case
{
    const char *buttons;
    int bitmap, button, padding, indent; /* 0: not set */
    DWORD style;
} cases[] =
{
    {"bbbbbb", 0, 0, 0, 0, 0},
    {"bbbbbb", 0, 0, 0, 0, TBSTYLE_FLAT},
    {"bbbbbb", 8, 0, 0, 0, 0},
    {"bbbbbb", 24, 0, 0, 0, 0},
    {"bbbbbb", 1, 0, 0, 0, 0},
    {"bbbbbb", 0, 20, 0, 0, 0},
    {"bbbbbb", 0, 30, 0, 0, 0},
    {"bbbbbb", 0, 40, 0, 0, 0},
    {"bbbbbb", 8, 30, 0, 0, 0},
    {"bbbbbb", 24, 40, 0, 0, 0},
    {"bbbbbb", 0, 0, 2, 0, 0},
    {"bbbbbb", 0, 0, 15, 0, 0},
    {"bbbbbb", 0, 0, 0, 5, 0},
    {"bbbbbb", 0, 0, 0, 0, TBSTYLE_LIST},
    {"bbbbbb", 0, 0, 0, 0, TBSTYLE_FLAT | TBSTYLE_LIST | TBSTYLE_TRANSPARENT},
    {"bbhbbhbb", 0, 0, 0, 0, 0},
    {"bbsbbsbb", 0, 0, 0, 0, 0},
    {"bbsbbsbb", 0, 0, 0, 0, TBSTYLE_FLAT},
    {"bbSbbSbb", 0, 0, 0, 0, TBSTYLE_FLAT},
    {"bbbbbs", 0, 0, 0, 0, TBSTYLE_FLAT},
    {"bbbsbb", 0, 0, 0, 0, 0},
    {"bbbssbb", 0, 0, 0, 0, 0},
    {"bbwbwb", 0, 0, 0, 0, 0},
    {"wwww", 0, 0, 0, 0, 0},
    {"wwww", 8, 0, 0, 0, 0},
    {"bbdbdb", 0, 0, 0, 0, TBSTYLE_FLAT},
    {"AAAAAA", 0, 0, 0, 0, 0},
    {"aaaa", 0, 0, 0, 0, TBSTYLE_LIST},
    {"aaaa", 0, 0, 0, 0, TBSTYLE_FLAT},
    {"tttt", 0, 0, 0, 0, TBSTYLE_FLAT},
    {"tttt", 0, 0, 0, 0, TBSTYLE_LIST},
};

static void run_case( const struct wrap_case *c, int version )
{
    char last[400] = "", now[400];
    int width, start = 0, count = strlen( c->buttons );
    HMODULE module = GetModuleHandleA( 0 );

    for (width = 150; width >= 29; width--)
    {
        HWND parent = CreateWindowExA( 0, "wrap-width", "", WS_POPUP, 0, 0, width, 260, 0, 0, module, 0 );
        HWND bar = CreateWindowExA( 0, TOOLBARCLASSNAMEA, NULL, WS_CHILD | WS_VISIBLE | TBSTYLE_WRAPABLE | c->style, 0, 0, 0, 0, parent, (HMENU)5, module, NULL );
        int i, len = 0, prev = -1, right = 0;
        RECT r, client;
        LRESULT size;

        SendMessageA( bar, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0 );
        SendMessageA( bar, WM_SETFONT, (WPARAM)GetStockObject( SYSTEM_FONT ), 0 );
        if (strchr( c->buttons, 'd' )) SendMessageA( bar, TB_SETEXTENDEDSTYLE, 0, TBSTYLE_EX_DRAWDDARROWS );
        if (c->bitmap) SendMessageA( bar, TB_SETBITMAPSIZE, 0, MAKELONG( c->bitmap, 15 ));
        if (c->padding) SendMessageA( bar, TB_SETPADDING, 0, MAKELONG( c->padding, 6 ));
        if (c->button) SendMessageA( bar, TB_SETBUTTONSIZE, 0, MAKELONG( c->button, 22 ));
        if (c->indent) SendMessageA( bar, TB_SETINDENT, c->indent, 0 );
        for (i = 0; i < count; i++)
        {
            TBBUTTON b = {0, 10 + i, TBSTATE_ENABLED, BTNS_BUTTON, {0}, 0, -1};
            switch (c->buttons[i])
            {
            case 'h': b.fsState |= TBSTATE_HIDDEN; break;
            case 's': b.fsStyle = BTNS_SEP; break;
            case 'S': b.fsStyle = BTNS_SEP; b.iBitmap = 20; break;
            case 'a': b.fsStyle = BTNS_AUTOSIZE; b.iString = (INT_PTR)"text"; break;
            case 'A': b.fsStyle = BTNS_AUTOSIZE; break;
            case 't': b.iString = (INT_PTR)"text"; break;
            case 'd': b.fsStyle = BTNS_DROPDOWN; break;
            }
            SendMessageA( bar, TB_ADDBUTTONSA, 1, (LPARAM)&b );
            if (c->buttons[i] == 'w')
            {
                TBBUTTONINFOA info = {sizeof(info), TBIF_SIZE};
                info.cx = 40;
                SendMessageA( bar, TB_SETBUTTONINFOA, 10 + i, (LPARAM)&info );
            }
        }
        SendMessageA( bar, TB_AUTOSIZE, 0, 0 );
        size = SendMessageA( bar, TB_GETBUTTONSIZE, 0, 0 );
        GetClientRect( bar, &client );
        if (width == 150)
        {
            LRESULT padding = SendMessageA( bar, TB_GETPADDING, 0, 0 );
            printf( "CASE v%d %s bitmap %d button %d padding %d indent %d style %#lx: button %dx%d, padding %dx%d, client %ld\n", version, c->buttons, c->bitmap,
                    c->button, c->padding, c->indent, c->style, LOWORD( size ), HIWORD( size ), LOWORD( padding ), HIWORD( padding ), client.right );
        }
        now[0] = 0;
        for (i = 0; i < count; i++)
        {
            TBBUTTON b = {0};
            SendMessageA( bar, TB_GETBUTTON, i, (LPARAM)&b );
            if (b.fsState & TBSTATE_WRAP) len += sprintf( now + len, " %d", i );
        }
        len += sprintf( now + len, " |" );
        for (i = 0; i < count; i++)
        {
            if (!SendMessageA( bar, TB_GETITEMRECT, i, (LPARAM)&r )) continue;
            if (prev != -1 && r.top != prev) len += sprintf( now + len, " %d", right );
            prev = r.top;
            right = r.right;
        }
        sprintf( now + len, " %d", right );
        if (client.right != width) strcat( now, " CLIENT DIFFERS" );
        DestroyWindow( parent );
        if (width == 29) strcpy( now, "end" );
        if (strcmp( now, last ))
        {
            if (last[0]) printf( "  %d to %d:%s\n", width + 1, start, last );
            strcpy( last, now );
            start = width;
        }
    }
}

int main( int argc, char **argv )
{
    int version = argc > 1 ? atoi( argv[1] ) : 5, i;

    setvbuf( stdout, NULL, _IONBF, 0 );
    if (argc > 2)
    {
        static const char manifest[] = "<assembly xmlns=\"urn:schemas-microsoft-com:asm.v1\" manifestVersion=\"1.0\"><dependency><dependentAssembly>"
            "<assemblyIdentity type=\"win32\" name=\"Microsoft.Windows.Common-Controls\" version=\"6.0.0.0\" processorArchitecture=\"*\" "
            "publicKeyToken=\"6595b64144ccf1df\" language=\"*\"/></dependentAssembly></dependency></assembly>";
        WNDCLASSA wc = {0, DefWindowProcA, 0, 0, GetModuleHandleA( 0 ), 0, 0, 0, 0, "wrap-width"};
        INITCOMMONCONTROLSEX init = {sizeof(init), ICC_BAR_CLASSES};
        BOOL (WINAPI *init_controls)( const INITCOMMONCONTROLSEX * );

        if (version == 6)
        {
            char dir[MAX_PATH], path[MAX_PATH];
            ACTCTXA ctx = {sizeof(ctx)};
            ULONG_PTR cookie;
            HANDLE file, handle;
            DWORD written;

            GetTempPathA( sizeof(dir), dir );
            GetTempFileNameA( dir, "wrw", 0, path );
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
        run_case( &cases[atoi( argv[2] )], version );
        return 0;
    }
    for (i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); i++)
    {
        STARTUPINFOA si = {sizeof(si)};
        PROCESS_INFORMATION pi;
        char command[MAX_PATH + 40];
        DWORD code;

        sprintf( command, "\"%s\" %d %d", argv[0], version, i );
        if (!CreateProcessA( NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi )) { printf( "INVALID, case %d not started\n", i ); continue; }
        if (WaitForSingleObject( pi.hProcess, 5000 )) { TerminateProcess( pi.hProcess, 3 ); WaitForSingleObject( pi.hProcess, 1000 ); printf( "CASE v%d number %d doesn't come back\n", version, i ); }
        GetExitCodeProcess( pi.hProcess, &code );
        if (code && code != 3) printf( "CASE v%d number %d exit %#lx\n", version, i, code );
    }
    printf( "DONE\n" );
    return 0;
}
