/* shadows.c - the narrow shadow windows around a panel, shown before or after the panel. AI-assisted (Claude), LGPL-2.1-or-later.
 *
 *   shadows.exe before|after|hidden [activate]
 *
 * The main window owns a panel, the panel owns four layered windows. before: the four are shown, then the panel;
 * after: the panel, then the four; hidden: the panel is never shown. activate: the four are shown
 * with SW_SHOW, which activates them, otherwise with SW_SHOWNA.
 */
#include <windows.h>
#include <stdio.h>

static void pump( DWORD ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;
    do
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        Sleep( 5 );
    } while ((int)(end - GetTickCount()) > 0);
}

int main( int argc, char **argv )
{
    static const RECT rects[4] = {{294,194,300,535},{578,194,584,535},{300,194,578,200},{300,529,578,535}};
    WNDCLASSA cls = { 0, DefWindowProcA, 0, 0, GetModuleHandleA( 0 ), 0, 0, (HBRUSH)(COLOR_WINDOW + 1), 0, "shadows_test" };
    const char *mode = argc > 1 ? argv[1] : "before";
    HWND top, panel, shadows[4];
    int i;

    RegisterClassA( &cls );
    top = CreateWindowA( "shadows_test", "main", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 40, 40, 900, 650, 0, 0, 0, 0 );
    pump( 500 );
    panel = CreateWindowExA( WS_EX_TOOLWINDOW, "shadows_test", "panel", WS_POPUP, 300, 200, 278, 329, top, 0, 0, 0 );
    for (i = 0; i < 4; i++)
    {
        shadows[i] = CreateWindowExA( WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE, "shadows_test", "", WS_POPUP,
                                      rects[i].left, rects[i].top, rects[i].right - rects[i].left, rects[i].bottom - rects[i].top, panel, 0, 0, 0 );
        SetLayeredWindowAttributes( shadows[i], 0, 128, LWA_ALPHA );
    }
    printf( "main %p panel %p shadows %p %p %p %p\n", top, panel, shadows[0], shadows[1], shadows[2], shadows[3] );
    fflush( stdout );
    if (!strcmp( mode, "after" )) { ShowWindow( panel, SW_SHOWNA ); pump( 50 ); }
    for (i = 0; i < 4; i++) ShowWindow( shadows[i], argc > 2 ? SW_SHOW : SW_SHOWNA );
    pump( 50 );
    if (!strcmp( mode, "before" )) ShowWindow( panel, SW_SHOWNA );
    pump( 1000 );
    return 0;
}
