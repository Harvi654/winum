/* LD_PRELOAD: the driver can't post one of its messages, as when the server has no memory (R190). Only its message for a config. Which one is in
 * the file that REFUSE_POST_FILE names, 1 for the next one, 2 for that after it, and the file is deleted then. 0 refuses nothing.
 *   gcc -shared -fPIC -O2 -Wall -DMESSAGE=0x80001000 -o refuse-post.so refuse-post.c -ldl
 * MESSAGE is WM_WAYLAND_CONFIGURE of waylanddrv.h.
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
    char text[2] = "";
    int file;

    if (!next) next = dlsym( dlopen( "win32u.so", RTLD_LAZY | RTLD_NOLOAD ), "NtUserPostMessage" );
    if (msg == MESSAGE && name && (file = open( name, O_RDWR )) >= 0)
    {
        if (read( file, text, 1 ) == 1 && text[0] > '1')
        {
            text[0]--;
            if (pwrite( file, text, 1, 0 ) != 1) text[0] = 0;
        }
        else if (text[0] == '1')
        {
            unlink( name );
            close( file );
            return write( 1, "REFUSED\n", 8 ) < 0;
        }
        close( file );
    }
    return next( hwnd, msg, wp, lp );
}
