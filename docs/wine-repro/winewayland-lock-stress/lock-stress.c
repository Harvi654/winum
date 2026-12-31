/* Things that threads of one program do at the same time in the driver. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   lock-stress.exe ime|source|empty|pointer [SECONDS]
 *
 * ime:    the main thread moves the caret of the window with the keyboard, another one makes a popup a child and back.
 * source: one thread draws a layered window from the DC of another window, that window moves all the time, and the thread of the
 *         layered window changes its region.
 * empty:  the same as source, with a part to be drawn that is outside of the window, so there is nothing to draw (R124).
 * pointer: a window under the mouse becomes a child and a popup again. The mouse has to be moved from outside. The driver destroys the
 *         surface of the window, and the thread that reads the events may have looked the window up already.
 * Prints the rounds, or "STUCK" and exit code 1 if one of the threads doesn't go on for 5 seconds. */
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static volatile LONG rounds[3], stop;
static HWND layered, source;
static int threads;

static DWORD CALLBACK watch_thread( void *arg )
{
    LONG old[3] = { -1, -1, -1 };
    int i;
    Sleep( 2000 );
    while (!stop)
    {
        for (i = 0; i < threads; i++)
        {
            if (old[i] == rounds[i])
            {
                printf( "STUCK thread %d after %ld, %ld, %ld rounds\n", i, rounds[0], rounds[1], rounds[2] );
                fflush( stdout );
                if (getenv( "STAY" )) Sleep( INFINITE );    /* for hang-report.py */
                TerminateProcess( GetCurrentProcess(), 1 );
            }
            old[i] = rounds[i];
        }
        Sleep( 5000 );
    }
    return 0;
}

static void pump(void)
{
    MSG msg;
    int i;
    /* not all of them, the other threads may send faster than this one reads */
    for (i = 0; i < 20 && PeekMessageW( &msg, NULL, 0, 0, PM_REMOVE ); i++) DispatchMessageW( &msg );
}

static HWND create( DWORD ex_style, DWORD style, int x, int y, int width, int height )
{
    return CreateWindowExW( ex_style, L"lock-stress", L"lock-stress", style, x, y, width, height, 0, 0, 0, NULL );
}

/* The driver destroys the surface of the window when it becomes a child, it does the same when its kind changes. The window
 * stays hidden, so that the main window keeps the keyboard. */
static DWORD CALLBACK popup_thread( void *arg )
{
    HWND other = create( WS_EX_TOOLWINDOW, WS_POPUP, 300, 300, 200, 200 ), hwnd = create( WS_EX_TOOLWINDOW, WS_POPUP, 300, 300, 100, 100 );
    while (!stop)
    {
        SetParent( hwnd, other );
        pump();
        SetParent( hwnd, NULL );
        pump();
        rounds[1]++;
    }
    return 0;
}

static DWORD CALLBACK region_thread( void *arg )
{
    layered = create( WS_EX_LAYERED | WS_EX_TOOLWINDOW, WS_POPUP, 500, 200, 200, 200 );
    ShowWindow( layered, SW_SHOWNA );
    SetEvent( arg );
    while (!stop)
    {
        SetWindowRgn( layered, CreateRectRgn( 0, 0, 100 + rounds[1] % 100, 200 ), FALSE );
        pump();
        rounds[1]++;
    }
    return 0;
}

static DWORD CALLBACK move_thread( void *arg )
{
    source = create( WS_EX_TOOLWINDOW, WS_POPUP, 100, 200, 200, 200 );
    ShowWindow( source, SW_SHOWNA );
    SetEvent( arg );
    while (!stop)
    {
        SetWindowPos( source, 0, 100 + rounds[2] % 50, 200, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE );
        pump();
        rounds[2]++;
    }
    return 0;
}

int main( int argc, char **argv )
{
    WNDCLASSW cls = { .lpfnWndProc = DefWindowProcW, .hbrBackground = (HBRUSH)(COLOR_WINDOW + 1), .lpszClassName = L"lock-stress" };
    DWORD seconds = argc > 2 ? atoi( argv[2] ) : 15, end;
    BOOL ime = argc > 1 && !strcmp( argv[1], "ime" );
    HANDLE ready = CreateEventW( NULL, FALSE, FALSE, NULL );
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, 0 };
    SIZE size = { 200, 200 };
    POINT zero = { 0, 0 };
    BOOL pointer = argc > 1 && !strcmp( argv[1], "pointer" );
    BOOL empty = argc > 1 && !strcmp( argv[1], "empty" );
    RECT outside = { 300, 300, 320, 320 };
    UPDATELAYEREDWINDOWINFO info = { .cbSize = sizeof(info), .psize = &size, .pptSrc = &zero, .pblend = &blend, .dwFlags = ULW_ALPHA };
    HWND under = 0;
    LONG failed = 0;
    HWND main_window;
    HDC hdc;

    RegisterClassW( &cls );
    main_window = create( 0, WS_OVERLAPPEDWINDOW | WS_VISIBLE, 50, 50, 700, 500 );
    SetForegroundWindow( main_window );
    for (end = GetTickCount() + 1500; (int)(end - GetTickCount()) > 0; Sleep( 10 )) pump();

    if (pointer) under = create( WS_EX_TOOLWINDOW, WS_POPUP | WS_VISIBLE, 400, 200, 500, 400 );
    else if (ime)
    {
        CreateThread( NULL, 0, popup_thread, NULL, 0, NULL );
        CreateCaret( main_window, NULL, 2, 16 );
        ShowCaret( main_window );
    }
    else
    {
        CreateThread( NULL, 0, region_thread, ready, 0, NULL );
        WaitForSingleObject( ready, INFINITE );
        CreateThread( NULL, 0, move_thread, ready, 0, NULL );
        WaitForSingleObject( ready, INFINITE );
    }
    threads = pointer ? 1 : ime ? 2 : 3;
    CreateThread( NULL, 0, watch_thread, NULL, 0, NULL );

    for (end = GetTickCount() + 1000 * seconds; (int)(end - GetTickCount()) > 0; rounds[0]++)
    {
        if (pointer)
        {
            /* some time for the compositor to send the pointer to it */
            DWORD shown = GetTickCount() + 30;
            SetParent( under, main_window );
            SetParent( under, NULL );
            SetWindowPos( under, HWND_TOP, 400, 200, 500, 400, SWP_NOACTIVATE | SWP_SHOWWINDOW );
            while ((int)(shown - GetTickCount()) > 0) { pump(); Sleep( 1 ); }
        }
        else if (ime) SetCaretPos( rounds[0] % 500, rounds[0] % 300 );
        else
        {
            hdc = GetDC( source );
            info.hdcSrc = hdc;
            /* the first picture has to be a whole one */
            info.prcDirty = empty && rounds[0] ? &outside : NULL;
            if (!UpdateLayeredWindowIndirect( layered, &info )) failed++;
            ReleaseDC( source, hdc );
        }
        pump();
    }
    stop = 1;
    printf( "%s: %ld, %ld, %ld rounds, %ld calls failed, focus %d\n", argc > 1 ? argv[1] : "source", rounds[0], rounds[1], rounds[2], failed, GetFocus() == main_window );
    fflush( stdout );
    ExitProcess( 0 );
}
