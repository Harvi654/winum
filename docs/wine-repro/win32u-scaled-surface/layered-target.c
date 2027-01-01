/* Threads update the same layered window while another one changes the display mode.
 * layered-target.exe [SECONDS]. Prints DONE at its end. NOT FOR WINDOWS: so many changes of the mode froze a virtual machine.
 * Any thread may call UpdateLayeredWindow(), and Wine replaces what is behind the picture of the window in that thread.
 * Original AI-assisted (Claude), LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

static HWND window;
static volatile LONG stop, updated, refused;

static DWORD WINAPI update( void *arg )
{
    BITMAPINFO info = {{sizeof(info.bmiHeader), 400, -300, 1, 32}};
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    POINT zero = {0, 0};
    SIZE size = {400, 300};
    HDC dc = CreateCompatibleDC( 0 );
    DWORD *bits;
    int i;

    SelectObject( dc, CreateDIBSection( dc, &info, DIB_RGB_COLORS, (void **)&bits, 0, 0 ) );
    for (i = 0; i < 400 * 300; i++) bits[i] = 0xff00c000;
    while (!stop) InterlockedIncrement( UpdateLayeredWindow( window, 0, NULL, &size, dc, &zero, 0, &blend, ULW_ALPHA ) ? &updated : &refused );
    return 0;
}

int main( int argc, char **argv )
{
    static const int modes[][2] = {{640, 480}, {800, 600}, {1024, 768}};
    DWORD end = GetTickCount() + 1000 * (argc > 1 ? atoi( argv[1] ) : 15);
    DEVMODEA mode = {.dmSize = sizeof(mode), .dmFields = DM_PELSWIDTH | DM_PELSHEIGHT};
    unsigned int i, changes = 0, failed = 0;
    HANDLE threads[3];
    MSG msg;

    setvbuf( stdout, NULL, _IONBF, 0 );
    window = CreateWindowExA( WS_EX_LAYERED, "static", "layered-target", WS_POPUP | WS_VISIBLE, 0, 0, 400, 300, 0, 0, 0, 0 );
    for (i = 0; i < 3; i++) threads[i] = CreateThread( NULL, 0, update, NULL, 0, NULL );
    for (i = 0; (int)(end - GetTickCount()) > 0; i++)
    {
        mode.dmPelsWidth = modes[i % 3][0];
        mode.dmPelsHeight = modes[i % 3][1];
        if (ChangeDisplaySettingsA( &mode, CDS_FULLSCREEN )) failed++; else changes++;
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
    }
    stop = 1;
    WaitForMultipleObjects( 3, threads, TRUE, 5000 );
    ChangeDisplaySettingsA( NULL, 0 );
    printf( "DONE changes=%u failed=%u updated=%ld refused=%ld\n", changes, failed, updated, refused );
    return 0;
}
