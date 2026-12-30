/* Ends a measurement that takes too long, with a line that says so, instead of leaving the user in front of a window.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
static DWORD CALLBACK watchdog_thread( void *seconds )
{
    Sleep( (DWORD)(DWORD_PTR)seconds * 1000 );
    printf( "\nINVALID, not ready after %lu seconds, ended\n", (DWORD)(DWORD_PTR)seconds );
    fflush( stdout );
    TerminateProcess( GetCurrentProcess(), 3 );
    return 0;
}

static void start_watchdog( DWORD seconds )
{
    CloseHandle( CreateThread( NULL, 0, watchdog_thread, (void *)(DWORD_PTR)seconds, 0, NULL ) );
}
