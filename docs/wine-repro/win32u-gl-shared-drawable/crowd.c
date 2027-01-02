/* Several threads of a process draw into the same window of another one. Does one that waits for an image go on when the others give theirs back?
 *   crowd.exe own|bare THREADS [FILE]
 * own: each thread has its own context in the same window. bare: only the first has one, the others call SwapBuffers() without.
 * First they draw in turn, then all at once.
 * Without FILE: 60 frames each, at once. Nothing fails on purpose.
 * With FILE, for a test build that looks there (../win32u-gl-import-failed): each of them draws one frame, holds its image for 400 ms, and then the
 * image can't be imported, so it goes back. With four threads the fourth one waits for an image meanwhile (R188).
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX 8
static HWND window;
static HANDLE turn[MAX], ready, go;
static volatile LONG done, drew, refused;
static LONG took[MAX];
static const char *file_name;
static int frames = 60;
static BOOL bare;

static void who_fails( const char *side )
{
    FILE *file = fopen( file_name, "w" );
    if (!file) ExitProcess( 2 );
    fputs( side, file );
    fclose( file );
}

static DWORD WINAPI drawer( void *arg )
{
    PIXELFORMATDESCRIPTOR pfd = { sizeof(pfd), 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 24 };
    int number = (INT_PTR)arg, i;
    HDC dc = GetDC( window );
    DWORD start;
    HGLRC ctx;

    WaitForSingleObject( turn[number], INFINITE );
    if (!(bare && number) && (!SetPixelFormat( dc, ChoosePixelFormat( dc, &pfd ), &pfd ) || !(ctx = wglCreateContext( dc )) || !wglMakeCurrent( dc, ctx )))
    {
        printf( "INVALID thread %d has no context, error %lu\n", number, GetLastError() );
        ExitProcess( 2 );
    }
    for (i = 0; i < 2; i++)
    {
        if (!bare || !number) { glClearColor( 0, 1, 0, 1 ); glClear( GL_COLOR_BUFFER_BIT ); }
        SwapBuffers( dc );
    }
    SetEvent( ready );
    WaitForSingleObject( go, INFINITE );
    for (i = 0; i < frames; i++)
    {
        start = GetTickCount();
        if (!bare || !number) { glClearColor( 0, 0, 1, 1 ); glClear( GL_COLOR_BUFFER_BIT ); }
        InterlockedIncrement( SwapBuffers( dc ) ? &drew : &refused );
        start = GetTickCount() - start;
        if (start > took[number]) took[number] = start;
    }
    InterlockedIncrement( &done );
    if (!number && file_name)
    {
        /* later the first one draws a good frame, which the host gives back */
        WaitForSingleObject( turn[0], INFINITE );
        SwapBuffers( dc );
        SetEvent( ready );
    }
    Sleep( INFINITE );
    return 0;
}

static int produce( int count )
{
    int i, first;

    ready = CreateEventA( NULL, FALSE, FALSE, NULL );
    go = CreateEventA( NULL, TRUE, FALSE, NULL );
    for (i = 0; i < count; i++)
    {
        turn[i] = CreateEventA( NULL, FALSE, FALSE, NULL );
        CreateThread( NULL, 0, drawer, (void *)(INT_PTR)i, 0, NULL );
        SetEvent( turn[i] );
        if (WaitForSingleObject( ready, 10000 )) { printf( "INVALID thread %d doesn't draw\n", i ); ExitProcess( 2 ); }
    }
    Sleep( 300 );
    if (file_name)
    {
        frames = 1;
        who_fails( "producer-slow" );
    }
    SetEvent( go );
    for (i = 0; i < (file_name ? 30 : 100) && done < count; i++) Sleep( 100 );
    first = done;
    printf( "%d of %d threads are back after %d ms, drew %ld refused %ld\n", first, count, i * 100, drew, refused );
    if (file_name) who_fails( "none" );
    if (file_name && first < count)
    {
        SetEvent( turn[0] );
        WaitForSingleObject( ready, 3000 );
        Sleep( 500 );
        printf( "%ld of %d after another frame of the first one\n", done, count );
    }
    for (i = 0; i < count; i++) printf( "%sthread %d %ld ms", i ? ", " : "the longest frame: ", i, took[i] );
    printf( "\n%s\n", first == count ? "PASSED" : "FAILED" );
    fflush( stdout );
    ExitProcess( first != count );
}

int main( int argc, char **argv )
{
    PROCESS_INFORMATION info;
    STARTUPINFOA startup = { sizeof(startup) };
    char command[MAX_PATH * 2];
    DWORD code;
    MSG msg;

    if (argc > 4 && !strcmp( argv[1], "produce" ))
    {
        window = (HWND)(UINT_PTR)strtoul( argv[2], NULL, 16 );
        bare = !strcmp( argv[3], "bare" );
        file_name = argc > 5 ? argv[5] : NULL;
        return produce( atoi( argv[4] ) );
    }
    if (argc < 3 || atoi( argv[2] ) < 1 || atoi( argv[2] ) > MAX) return 2;
    window = CreateWindowA( "static", "crowd", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 50, 50, 400, 300, 0, 0, 0, 0 );
    sprintf( command, "%s produce %lx %s %s %s", argv[0], (unsigned long)(UINT_PTR)window, argv[1], argv[2], argc > 3 ? argv[3] : "" );
    if (!CreateProcessA( NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &startup, &info )) return 2;
    while (MsgWaitForMultipleObjects( 1, &info.hProcess, FALSE, 30000, QS_ALLINPUT ) == 1)
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
    if (!GetExitCodeProcess( info.hProcess, &code ) || code == STILL_ACTIVE) { TerminateProcess( info.hProcess, 3 ); return 3; }
    return code;
}
