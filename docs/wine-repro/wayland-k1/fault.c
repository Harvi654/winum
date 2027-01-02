/* Makes one request of a producer of cycles.c fail, in any Wine build, without changing it. Loaded with LD_PRELOAD:
 * win32u.so finds this wine_server_call() before the one of ntdll.so.
 *   open     the first swapchain is created in the host, then the producer can't open its mutex (R42)
 *   post     the presents 4, 5 and 6 can't be posted, so all three images are away (R43)
 *   destroy  the first destroy can't be posted (R43)
 *   both     the first three presents of the last producer can't be posted, and then it can't lock the mutex to take the image back (R49)
 *   waitfail the presenter in the host can't wait for more than its messages (R39)
 *   export   the last producer asks six times for a swapchain. Its first, second or third image can't be made, twice each (R62)
 *   refuse   the host can't lock the mutex once, to give an image of the last producer back (R169)
 *   refuse3  the same three times in a row, so all three images are away (R169)
 *   refuseall  from then on it can never lock one again, also not to end a swapchain (R169)
 *   gone     from the moment when its window goes away the host can never lock one again (R180)
 *   overtaken, back, backfail  the same once, in the last two from the moment when the window gets another size (R180)
 * With import-failed.c: if the file that WINUM_IMPORT_TEST names has "producer-twice", the producer can't give an image back either that it didn't
 * queue (R170).
 * Writes "K1N4 fault X PROCESS:THREAD", with export also the attempt and which of its images it was. The end is an argument of the producer, all other processes are left alone, except
 * with waitfail, export and refuse. Build against the headers of the same
 * Wine source, the request numbers change:
 *   gcc -shared -fPIC -O2 -Wall -D__WINESRC__ -DWINE_UNIX_LIB -I$BUILD/include -I$WINE/include -o fault.so fault.c -ldl
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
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

static unsigned int fail_with( const char *name, const char *more )
{
    static TEB *(WINAPI *teb)(void);
    char text[80];

    if (!teb) teb = dlsym( dlopen( "ntdll.so", RTLD_LAZY | RTLD_NOLOAD ), "NtCurrentTeb" );
    snprintf( text, sizeof(text), "K1N4 %s %04x:%04x%s\n", name, HandleToULong( teb()->ClientId.UniqueProcess ),
              HandleToULong( teb()->ClientId.UniqueThread ), more );
    if (write( 2, text, strlen( text ) ) < 0) return STATUS_UNSUCCESSFUL;
    return STATUS_NO_MEMORY;
}

static unsigned int fail( const char *name ) { return fail_with( name, "" ); }

static __thread int presenter; /* this thread made a swapchain in the host */

/* Only the presenter, and only when it waits for something else besides its messages. Each failure is written,
 * up to 1000, then only that there are too many. */
NTSTATUS WINAPI NtWaitForMultipleObjects( DWORD count, const HANDLE *handles, WAIT_TYPE type, BOOLEAN alertable, const LARGE_INTEGER *timeout )
{
    static NTSTATUS (WINAPI *next)( DWORD, const HANDLE *, WAIT_TYPE, BOOLEAN, const LARGE_INTEGER * );
    static atomic_int host = -1, fails;
    int n;

    if (!next) next = dlsym( dlopen( "ntdll.so", RTLD_LAZY | RTLD_NOLOAD ), "NtWaitForMultipleObjects" );
    if (host == -1) host = is_end( "waitfail" ) && !is_end( "produce" );
    if (!host || !presenter || count < 2) return next( count, handles, type, alertable, timeout );
    if (!(n = fails++)) fail( "fault waitfail" );
    if (n < 1000) fail( "failed wait" );
    if (n == 1000) fail( "fault waitstorm" );
    return STATUS_INVALID_HANDLE;
}

unsigned int CDECL wine_server_call( void *ptr )
{
    static unsigned int (CDECL *next)( void * );
    static atomic_int opens, presents, destroys, armed;
    static __thread int posted;
    const struct __server_request_info *info = ptr;
    void *ntdll;

    if (!next)
    {
        if (!(ntdll = dlopen( "ntdll.so", RTLD_LAZY | RTLD_NOLOAD ))) _exit( 99 );
        next = dlsym( ntdll, "wine_server_call" );
    }
    if (info->u.req.request_header.req == REQ_d3dkmt_object_create)
    {
        static int attempts, images; /* only used by the presenter */
        presenter = 1;
        if (armed && is_end( "export" ) && info->u.req.d3dkmt_object_create_request.type == D3DKMT_RESOURCE && images++ == attempts % 3)
        {
            char more[40];
            snprintf( more, sizeof(more), " attempt=%d image=%d", attempts + 1, images );
            images = 0;
            if (++attempts == 6) armed = 0;
            return fail_with( "fault export", more );
        }
    }
    /* cycles.c says that the last producer comes */
    if (info->u.req.request_header.req == REQ_send_message && info->u.req.send_message_request.type == MSG_POSTED &&
        info->u.req.send_message_request.msg == WM_APP + 62 && (is_end( "export" ) || is_end( "refuse" ) || is_end( "refuse3" ) || is_end( "refuseall" )
         || is_end( "gone" ) || is_end( "overtaken" ) || is_end( "back" ) || is_end( "backfail" ))) armed = 1;
    if (getenv( "WINUM_IMPORT_TEST" ) && is_end( "produce" ))
    {
        /* locked a second time and nothing was posted meanwhile */
        static __thread int locks;
        char text[32] = "";
        FILE *file;
        if (info->u.req.request_header.req == REQ_send_message) locks = 0;
        if (info->u.req.request_header.req == REQ_d3dkmt_object_open) locks = 0;
        if (info->u.req.request_header.req == REQ_d3dkmt_mutex_acquire && !info->u.req.d3dkmt_mutex_acquire_request.wait_handle && ++locks == 2)
        {
            locks = 0;
            if ((file = fopen( getenv( "WINUM_IMPORT_TEST" ), "r" ))) { if (!fgets( text, sizeof(text), file )) text[0] = 0; fclose( file ); }
            if (!strncmp( text, "producer-twice", 14 )) return fail( "fault lock" );
        }
    }
    if (armed && presenter && info->u.req.request_header.req == REQ_d3dkmt_mutex_acquire && !info->u.req.d3dkmt_mutex_acquire_request.wait_handle)
    {
        /* the host only locks it to give an image back, and at the end */
        static atomic_int locks;
        int count = ++locks;
        if (is_end( "gone" ) || (count == 1 && (is_end( "overtaken" ) || is_end( "back" ) || is_end( "backfail" )))) return fail( "fault refuse" );
        if (count == 4 && is_end( "refuse" )) return fail( "fault refuse" );
        if (count >= 4 && count < 7 && is_end( "refuse3" )) return fail( "fault refuse" );
        if (count >= 4 && is_end( "refuseall" )) return fail( "fault refuse" );
    }
    if (info->u.req.request_header.req == REQ_d3dkmt_object_open)
    {
        if (info->u.req.d3dkmt_object_open_request.type == D3DKMT_MUTEX && is_end( "open" ) && !opens++)
            return fail( "fault open" );
    }
    else if (info->u.req.request_header.req == REQ_send_message && info->u.req.send_message_request.type == MSG_POSTED)
    {
        unsigned int msg = info->u.req.send_message_request.msg;
        int count;
        if (msg == WM_WINE_SWAPCHAIN_PRESENT && is_end( "post" ) && (count = presents++) >= 3 && count < 6)
            return fail( "fault post" );
        if (msg == WM_WINE_SWAPCHAIN_PRESENT && is_end( "both" ) && (count = presents++) >= 3 && count < 6)
        {
            posted = 1;
            return fail( "fault post" );
        }
        if (msg == WM_WINE_SWAPCHAIN_DESTROY && is_end( "destroy" ) && !destroys++)
            return fail( "fault destroy" );
    }
    else if (posted && info->u.req.request_header.req == REQ_d3dkmt_mutex_acquire)
    {
        posted = 0;
        return fail( "fault lock" );
    }
    return next( ptr );
}
