/* Where does a toolbar with TBSTYLE_WRAPABLE begin a new row? The buttons are those of test_sizes() in Wine's comctl32/tests/toolbar.c up
 * to its line 1552, in windows of other widths. Measures, has no expected values. Shows no window.
 * Original AI-assisted (Claude), LGPL-2.1-or-later. */
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>

static int measure( HWND bar, int *rows, char *wraps, int size )
{
    int i, count = SendMessageA( bar, TB_BUTTONCOUNT, 0, 0 ), last = -1000, len = 0;
    *rows = 0; wraps[0] = 0;
    for (i = 0; i < count; i++)
    {
        TBBUTTON b = {0}; RECT r = {0};
        SendMessageA( bar, TB_GETBUTTON, i, (LPARAM)&b );
        SendMessageA( bar, TB_GETITEMRECT, i, (LPARAM)&r );
        if (r.top != last) { (*rows)++; last = r.top; }
        if ((b.fsState & TBSTATE_WRAP) && len < size - 8) len += sprintf( wraps + len, " %d", i );
    }
    return count;
}

static void show( int width, BOOL details )
{
    static const TBBUTTON first[] =
    {
        {-1, 1, TBSTATE_ENABLED, BTNS_BUTTON, {0}, 0, -1}, {-1, 3, TBSTATE_ENABLED, BTNS_BUTTON, {0}, 0, -1},
        {-1, 5, TBSTATE_ENABLED, BTNS_SEP, {0}, 0, -1}, {-1, 7, TBSTATE_ENABLED, BTNS_BUTTON, {0}, 0, -1},
        {-1, 9, 0, BTNS_BUTTON, {0}, 0, -1},
    };
    static const TBBUTTON more[] =
    {
        {0, 10, TBSTATE_WRAP | TBSTATE_ENABLED, 0, {0}, 0, -1}, {0, 11, 0, 0, {0}, 0, -1},
    };
    HWND parent = CreateWindowExA( 0, "toolbar-wrap", "Blah", WS_OVERLAPPEDWINDOW, 50, 50, width, 260, 0, 0, GetModuleHandleA( 0 ), 0 ), bar;
    TBBUTTON buttons[5] = {{0}};
    char wraps[200];
    RECT r, c, b;
    int i, rows, count;

    for (i = 0; i < 5; i++) { buttons[i] = first[i]; buttons[i].iBitmap = 0; }
    GetWindowRect( parent, &r ); GetClientRect( parent, &c );
    bar = CreateWindowExA( 0, TOOLBARCLASSNAMEA, NULL, WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, parent, (HMENU)5, GetModuleHandleA( 0 ), NULL );
    SendMessageA( bar, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0 );
    SendMessageA( bar, TB_AUTOSIZE, 0, 0 );
    SendMessageA( bar, WM_SETFONT, (WPARAM)GetStockObject( SYSTEM_FONT ), 0 );
    SendMessageA( bar, TB_ADDBUTTONSA, 5, (LPARAM)buttons );
    SendMessageA( bar, TB_AUTOSIZE, 0, 0 );
    SendMessageA( bar, TB_ADDBUTTONSA, 2, (LPARAM)more );
    SendMessageA( bar, TB_AUTOSIZE, 0, 0 );
    SetWindowLongA( bar, GWL_STYLE, GetWindowLongA( bar, GWL_STYLE ) | TBSTYLE_WRAPABLE );
    for (i = 0; i < 16; i++) SendMessageA( bar, TB_ADDBUTTONSA, 2, (LPARAM)more );
    count = measure( bar, &rows, wraps, sizeof(wraps) );
    GetWindowRect( bar, &b );
    SendMessageA( bar, TB_GETITEMRECT, 31, (LPARAM)&r );
    printf( "width %d client %ld bar %ldx%ld buttons %d rows %d wrap after%s, button 31 %ld,%ld to %ld,%ld\n", width, c.right,
            b.right - b.left, b.bottom - b.top, count, rows, wraps, r.left, r.top, r.right, r.bottom );
    for (i = 0; details && i < count; i++)
    {
        SendMessageA( bar, TB_GETITEMRECT, i, (LPARAM)&r );
        printf( "  button %d: %ld,%ld to %ld,%ld\n", i, r.left, r.top, r.right, r.bottom );
    }
    DestroyWindow( parent );
}

int main(void)
{
    WNDCLASSA wc = {CS_HREDRAW | CS_VREDRAW, DefWindowProcA, 0, 0, GetModuleHandleA( 0 ), 0, 0, GetSysColorBrush( COLOR_WINDOW ), 0, "toolbar-wrap"};
    INITCOMMONCONTROLSEX init = {sizeof(init), ICC_BAR_CLASSES};
    IMAGE_NT_HEADERS *nt = (void *)((char *)GetModuleHandleA( 0 ) + ((IMAGE_DOS_HEADER *)GetModuleHandleA( 0 ))->e_lfanew);
    int width;

    setvbuf( stdout, NULL, _IONBF, 0 );
    InitCommonControlsEx( &init );
    RegisterClassA( &wc );
    printf( "subsystem %d.%d, size frame %d, padding %d, dpi %d\n", nt->OptionalHeader.MajorSubsystemVersion,
            nt->OptionalHeader.MinorSubsystemVersion, GetSystemMetrics( SM_CXSIZEFRAME ), GetSystemMetrics( 92 /* SM_CXPADDEDBORDER */ ),
            GetDeviceCaps( GetDC( 0 ), LOGPIXELSX ));
    for (width = 655; width <= 710; width++) show( width, FALSE );
    show( 680, TRUE );
    return 0;
}
