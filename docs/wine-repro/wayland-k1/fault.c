/* Makes one request of a producer of cycles.c fail, in any Wine build, without changing it. Loaded with LD_PRELOAD:
 * win32u.so finds this wine_server_call() before the one of ntdll.so.
 *   open     the first swapchain is created in the host, then the producer can't open its mutex (R42)
 *   post     the presents 4, 5 and 6 can't be posted, so all three images are away (R43)
 *   destroy  the first destroy can't be posted (R43)
 * The end is an argument of the producer, all other processes are left alone. Build against the headers of the same
 * Wine source, the request numbers change:
 *   gcc -shared -fPIC -O2 -Wall -D__WINESRC__ -DWINE_UNIX_LIB -I$BUILD/include -I$WINE/include -o fault.so fault.c -ldl
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <fcntl.h>
#include <stdatomic.h>
#include <string.h>
#include <unistd.h>
#include "ntstatus.h"
#define WIN32_NO_STATUS
#include "windef.h"
#include "winbase.h"
#include "winternl.h"
#include "ntuser.h"
#include "wine/server.h"

static int is_end( const char *name )
{
    char line[512];
    int fd = open( "/proc/self/cmdline", O_RDONLY ), i, len = fd < 0 ? 0 : read( fd, line, sizeof(line) - 1 );
    if (fd >= 0) close( fd );
    if (len <= 0) return 0;
    line[len] = 0;
    for (i = 0; i < len; i++) if (line[i] == ' ') line[i] = 0;
    for (i = 0; i < len; i += strlen( line + i ) + 1) if (!strcmp( line + i, name )) return 1;
    return 0;
}

static unsigned int fail( const char *text )
{
    if (write( 2, text, strlen( text ) ) < 0) return STATUS_UNSUCCESSFUL;
    return STATUS_NO_MEMORY;
}

unsigned int CDECL wine_server_call( void *ptr )
{
    static unsigned int (CDECL *next)( void * );
    static atomic_int opens, presents, destroys;
    const struct __server_request_info *info = ptr;
    void *ntdll;

    if (!next)
    {
        if (!(ntdll = dlopen( "ntdll.so", RTLD_LAZY | RTLD_NOLOAD ))) _exit( 99 );
        next = dlsym( ntdll, "wine_server_call" );
    }
    if (info->u.req.request_header.req == REQ_d3dkmt_object_open)
    {
        if (info->u.req.d3dkmt_object_open_request.type == D3DKMT_MUTEX && is_end( "open" ) && !opens++)
            return fail( "K1N4 fault open\n" );
    }
    else if (info->u.req.request_header.req == REQ_send_message && info->u.req.send_message_request.type == MSG_POSTED)
    {
        unsigned int msg = info->u.req.send_message_request.msg;
        int count;
        if (msg == WM_WINE_SWAPCHAIN_PRESENT && is_end( "post" ) && (count = presents++) >= 3 && count < 6)
            return fail( "K1N4 fault post\n" );
        if (msg == WM_WINE_SWAPCHAIN_DESTROY && is_end( "destroy" ) && !destroys++)
            return fail( "K1N4 fault destroy\n" );
    }
    return next( ptr );
}
