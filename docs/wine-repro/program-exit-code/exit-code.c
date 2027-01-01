#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
int main( int argc, char **argv )
{
    const char *how = argc > 1 ? argv[1] : "return";
    if (!strcmp( how, "exit" )) exit( 0x12345660 );
    if (!strcmp( how, "exitprocess" )) ExitProcess( 0x22345660 );
    if (!strcmp( how, "terminate" )) TerminateProcess( GetCurrentProcess(), 0x32345660 );
    if (!strcmp( how, "sleep" )) Sleep( 20000 );
    if (!strcmp( how, "other" ))
    {
        PROCESS_INFORMATION pi; STARTUPINFOA si = {sizeof(si)}; char cmd[] = "ex.exe sleep"; DWORD code = 0;
        CreateProcessA( NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi );
        Sleep( 500 ); TerminateProcess( pi.hProcess, 0x42345660 ); WaitForSingleObject( pi.hProcess, 5000 );
        GetExitCodeProcess( pi.hProcess, &code ); printf( "killed %lx\n", code ); fflush( stdout );
    }
    return 0x52345660;
}
