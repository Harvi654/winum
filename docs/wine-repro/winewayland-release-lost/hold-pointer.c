/* Holds the mutex of the driver's pointer state (winewayland-lost-release-v6) and is ended with it, like a process that is stopped in the
 * middle. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   hold-pointer.exe [MS]
 *
 * x86_64-w64-mingw32-gcc -O2 -Wall -o hold-pointer.exe hold-pointer.c */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
int main( int argc, char **argv )
{
    HANDLE mutex = NULL;
    DWORD start = GetTickCount();
    while (!mutex && GetTickCount() - start < 20000) if (!(mutex = OpenMutexA( SYNCHRONIZE, FALSE, "__wine_wayland_pointer" ))) Sleep( 20 );
    if (!mutex) { printf( "HOLD INVALID there is no mutex\n" ); return 2; }
    printf( "HOLD wait %lu after %lu ms\n", WaitForSingleObject( mutex, 5000 ), GetTickCount() - start ); fflush( stdout );
    Sleep( argc > 1 ? atoi( argv[1] ) : 4000 );
    printf( "HOLD ends with it\n" ); fflush( stdout );
    TerminateProcess( GetCurrentProcess(), 0 );
    return 0;
}
