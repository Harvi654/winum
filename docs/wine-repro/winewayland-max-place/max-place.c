/* A maximized window: what the program knows of its place, and where the mouse is for it. max-place.py moves the real mouse and looks at the
 * screen. The client area is red, with a white point of 4x4 at its top left. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   x86_64-w64-mingw32-gcc -O2 -Wall -o max-place.exe max-place.c -lgdi32 */
#include <windows.h>
#include <windowsx.h>
#include <stdio.h>

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    PAINTSTRUCT ps;
    RECT rect, point = {0, 0, 4, 4};
    HBRUSH red;

    switch (msg)
    {
    case WM_MOUSEMOVE:
    {
        POINT pt = {GET_X_LPARAM( lp ), GET_Y_LPARAM( lp )};
        ClientToScreen( hwnd, &pt );
        printf( "MOUSE client %ld,%ld\n", pt.x, pt.y );
        return 0;
    }
    case WM_NCMOUSEMOVE:
        printf( "MOUSE nc%d %d,%d\n", (int)wp, GET_X_LPARAM( lp ), GET_Y_LPARAM( lp ) );
        break;
    case WM_PAINT:
        BeginPaint( hwnd, &ps );
        GetClientRect( hwnd, &rect );
        red = CreateSolidBrush( RGB( 255, 0, 0 ) );
        FillRect( ps.hdc, &rect, red );
        FillRect( ps.hdc, &point, GetStockObject( WHITE_BRUSH ) );
        DeleteObject( red );
        EndPaint( hwnd, &ps );
        return 0;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

int main(void)
{
    WNDCLASSA class = {0};
    WINDOWPLACEMENT place = {sizeof(place)};
    MONITORINFO info = {sizeof(info)};
    DWORD start = GetTickCount(), told = 0;
    RECT window, client;
    POINT pt = {0, 0};
    HWND hwnd;
    MSG msg;

    setvbuf( stdout, NULL, _IONBF, 0 );
    class.lpfnWndProc = proc;
    class.lpszClassName = "max-place";
    class.hCursor = LoadCursorA( 0, (LPCSTR)IDC_ARROW );
    RegisterClassA( &class );
    hwnd = CreateWindowA( "max-place", "max-place", WS_OVERLAPPEDWINDOW, 50, 50, 600, 400, 0, 0, 0, 0 );
    ShowWindow( hwnd, SW_MAXIMIZE );
    while (GetTickCount() - start < 14000)
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        if (!told && GetTickCount() - start > 2500)
        {
            told = 1;
            GetWindowPlacement( hwnd, &place );
            GetWindowRect( hwnd, &window );
            GetClientRect( hwnd, &client );
            ClientToScreen( hwnd, &pt );
            GetMonitorInfoA( MonitorFromWindow( hwnd, 0 ), &info );
            printf( "PROGRAM %s, window %ld,%ld to %ld,%ld, client at %ld,%ld size %ldx%ld, work area %ld,%ld to %ld,%ld\n",
                    place.showCmd == SW_SHOWMAXIMIZED ? "maximized" : "not maximized", window.left, window.top, window.right, window.bottom,
                    pt.x, pt.y, client.right, client.bottom, info.rcWork.left, info.rcWork.top, info.rcWork.right, info.rcWork.bottom );
            printf( "READY\n" );
        }
        Sleep( 5 );
    }
    printf( "END\n" );
    return 0;
}
