/* LD_PRELOAD: the driver can't post one of its messages, as when the server has no memory (R190). Only its message for a config. Which one is in
 * the file that REFUSE_POST_FILE names, 1 for the next one, 2 for that after it, and the file is deleted then. 0 refuses nothing.
 * With a second number the thread waits so many ms before it gets the failure, and another thread may store a newer config meanwhile (R196).
 *   gcc -shared -fPIC -O2 -Wall -DMESSAGE=0x80001001 -o refuse-post.so refuse-post.c -ldl
 * MESSAGE is WM_WAYLAND_CONFIGURE of waylanddrv.h, the second one after WM_WINE_FIRST_DRIVER_MSG (0x80001000).
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

int NtUserPostMessage( void *hwnd, unsigned int msg, unsigned long wp, long lp )
{
    static int (*next)( void *, unsigned int, unsigned long, long );
    const char *name = getenv( "REFUSE_POST_FILE" );
    char text[12] = "";
    int file;

    if (!next) next = dlsym( dlopen( "win32u.so", RTLD_LAZY | RTLD_NOLOAD ), "NtUserPostMessage" );
    if (msg == MESSAGE && name && (file = open( name, O_RDWR )) >= 0)
    {
        if (read( file, text, sizeof(text) - 1 ) > 0 && text[0] > '1')
        {
            text[0]--;
            if (pwrite( file, text, 1, 0 ) != 1) text[0] = 0;
        }
        else if (text[0] == '1')
        {
            close( file );
            if (write( 1, "REFUSING\n", 9 ) < 0) return 0;
            usleep( atoi( text + 1 ) * 1000 );
            unlink( name );
            return write( 1, "REFUSED\n", 8 ) < 0;
        }
        close( file );
    }
    return next( hwnd, msg, wp, lp );
}
