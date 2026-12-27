/* What a program does between two mouse moves, and how the moves and its images travel. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   gcc -shared -fPIC -O2 -Wall -o timeline.so timeline.c
 *   TIMELINE_PROGRAM=Inventor.exe TIMELINE_DIRECTORY=/tmp LD_PRELOAD=$PWD/timeline.so wine Inventor.exe
 *
 * l4.sh does that with L4_TRACE=time. It changes nothing: it looks at the clock before and after the calls with which Wine asks wineserver,
 * waits or sleeps, and passes them on. In timeline-PID.txt only the main thread of that program is recorded.
 * It writes to TIMELINE_DIRECTORY/timeline-PID.txt, times in microseconds of CLOCK_MONOTONIC:
 *   A address file offset             a caller, written once
 *   M time duration cpu age           the program got a new mouse move. duration: since the one before, cpu: how much of that it computed,
 *                                     age: how old the move was, plus a constant
 *   q number caller count time max    in that duration: requests to wineserver (number: see requests-11.23.txt)
 *   w|i|s|n|p number caller count time max    waits for Windows objects from win32u, ioctl (number: its code), syscall, sleep, poll
 * And to events-PID.txt, from all threads of the program, also CLOCK_MONOTONIC in microseconds:
 *   E time stamp took                 the compositor sent a mouse move. stamp: its own time in milliseconds, took: how long the driver worked on it
 *   B time took                       the thread that reads these events was away for more than 3 ms, with all that it had read
 *   I time surface thread             a surface got a new image. surface: its number, not its name
 *   L time waited caller holder caller held    a thread waited for more than 2 ms for a lock of winewayland.so. holder: the thread that had it,
 *                                     the second caller: where it took it, held: for how long it had it then
 *   P time                            there is a pointer whose moves are not recorded
 *   D number                          so many lines were lost
 * No text, names or contents of windows are recorded. The layout of the messages is that of Wine 11.23. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <link.h>
#include <poll.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <time.h>
#include <unistd.h>

#define EXPORT __attribute__((visibility("default")))
#define CALLER __builtin_return_address( 0 )
#define REQUEST_SIZE 64
#define REQ_LIMIT 1000
#define WM_MOUSEMOVE 0x200

struct entry
{
    const void *caller;
    unsigned int number, count;
    long long time, max;
    char kind;
};

static int state;                 /* 0 not known, 1 another program, 2 recorded */
static char path[1024];
static unsigned int get_message;
static __thread int is_main;      /* 0 not known, 1 no, 2 yes */
static __thread int inside;       /* a recorded call makes others, or a signal came in between */
static struct entry entries[1024];
static const void *callers[1024];
static unsigned int entry_count, caller_count;
static char buffer[1 << 18];
static size_t used;
static long long last_move, last_cpu, last_flush;
static unsigned int last_key[3];
static int pending;               /* ntdll.so has sent this request and waits for the reply */

static long long now( clockid_t id )
{
    struct timespec ts;
    clock_gettime( id, &ts );
    return ts.tv_sec * 1000000000ll + ts.tv_nsec;
}

static void *next_of( const char *name )
{
    return dlsym( RTLD_NEXT, name );
}

/* the ones of libc, for this file itself */
static ssize_t real_write( int fd, const void *data, size_t size )
{
    static ssize_t (*next)( int, const void *, size_t );
    if (!next) next = next_of( "write" );
    return next( fd, data, size );
}

static ssize_t real_read( int fd, void *data, size_t size )
{
    static ssize_t (*next)( int, void *, size_t );
    if (!next) next = next_of( "read" );
    return next( fd, data, size );
}

/* The second file. Any thread may write to it, and Windows programs can stop their threads anywhere. So nobody waits
 * for the lock here: who does not get it loses the line. */
static char event_buffer[1 << 16], event_path[1024];
static size_t event_used;
static long long event_flushed;
static int event_lock, event_lost;
static __thread int reads_events;
static __thread long long reads_since;

static long long now_us(void)
{
    struct timespec ts;
    clock_gettime( CLOCK_MONOTONIC, &ts );
    return ts.tv_sec * 1000000ll + ts.tv_nsec / 1000;
}

static void event( const char *format, ... )
{
    long long time = now_us();
    int saved = errno;
    va_list args;

    if (__atomic_exchange_n( &event_lock, 1, __ATOMIC_ACQUIRE ))
    {
        __atomic_add_fetch( &event_lost, 1, __ATOMIC_RELAXED );
        return;
    }
    if (event_lost) event_used += sprintf( event_buffer + event_used, "D %d\n", __atomic_exchange_n( &event_lost, 0, __ATOMIC_RELAXED ) );
    va_start( args, format );
    event_used += vsnprintf( event_buffer + event_used, 256, format, args );
    va_end( args );
    if (event_used > sizeof(event_buffer) - 1000 || time - event_flushed > 200000)
    {
        int fd = open( event_path, O_WRONLY | O_APPEND | O_CLOEXEC );
        if (fd >= 0)
        {
            if (real_write( fd, event_buffer, event_used ) < 0) event_lost++;
            close( fd );
        }
        event_used = 0;
        event_flushed = time;
    }
    __atomic_store_n( &event_lock, 0, __ATOMIC_RELEASE );
    errno = saved;
}

static void flush(void)
{
    size_t done = 0;
    int output = open( path, O_WRONLY | O_APPEND | O_CLOEXEC );    /* each time: Wine closes files that it does not know */

    while (output >= 0 && done < used)
    {
        ssize_t ret = real_write( output, buffer + done, used - done );
        if (ret <= 0) break;
        done += ret;
    }
    if (output >= 0) close( output );
    used = 0;
}

static void print( const char *format, ... )
{
    va_list args;
    if (used > sizeof(buffer) - 600) flush();
    va_start( args, format );
    used += vsnprintf( buffer + used, 512, format, args );
    va_end( args );
}

static void start(void)
{
    const char *program = getenv( "TIMELINE_PROGRAM" ), *directory = getenv( "TIMELINE_DIRECTORY" ), *number = getenv( "TIMELINE_GET_MESSAGE" );
    char line[1024];
    int fd, i, len, found = 0;

    state = 1;
    if (!program || !directory || !number || !*program) return;
    if ((fd = open( "/proc/self/cmdline", O_RDONLY | O_CLOEXEC )) < 0) return;
    len = real_read( fd, line, sizeof(line) - 1 );
    close( fd );
    if (len <= 0) return;
    line[len] = 0;
    /* the program itself is the first argument that ends with .exe, the others are what it is told */
    for (i = 0; i < len; i += strlen( line + i ) + 1)
    {
        size_t size = strlen( line + i ), want = strlen( program );
        if (size < 4 || strcasecmp( line + i + size - 4, ".exe" )) continue;
        found = size >= want && !strcasecmp( line + i + size - want, program );
        break;
    }
    if (!found) return;
    snprintf( path, sizeof(path), "%s/timeline-%d.txt", directory, (int)getpid() );
    if ((fd = open( path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600 )) < 0) return;
    close( fd );
    snprintf( event_path, sizeof(event_path), "%s/events-%d.txt", directory, (int)getpid() );
    if ((fd = open( event_path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600 )) < 0) return;
    close( fd );
    get_message = atoi( number );
    last_move = now( CLOCK_MONOTONIC );
    last_cpu = now( CLOCK_THREAD_CPUTIME_ID );
    state = 2;
}

/* true if this call is to be recorded. leave() has to follow then */
static int enter(void)
{
    if (state == 1 || inside) return 0;
    if (!is_main) is_main = gettid() == getpid() ? 2 : 1;
    if (is_main != 2) return 0;
    inside = 1;
    if (!state) start();
    if (state == 2) return 1;
    inside = 0;
    return 0;
}

static void leave(void)
{
    __asm__ __volatile__( "" ::: "memory" );
    inside = 0;
}

static void add( char kind, unsigned int number, const void *caller, long long time )
{
    unsigned int i = ((unsigned long)caller * 31 + number * 7 + kind) % 1024, tries;

    for (tries = 0; tries < 64; tries++, i = (i + 1) % 1024)
    {
        struct entry *e = entries + i;
        if (!e->count)
        {
            if (entry_count > 900) return;
            entry_count++;
            e->kind = kind;
            e->number = number;
            e->caller = caller;
            e->time = e->max = 0;
        }
        else if (e->kind != kind || e->number != number || e->caller != caller) continue;
        e->count++;
        e->time += time;
        if (time > e->max) e->max = time;
        return;
    }
}

static void name_caller( const void *caller )
{
    unsigned int i;
    Dl_info info;

    for (i = 0; i < caller_count; i++) if (callers[i] == caller) return;
    if (caller_count == 1024 || !caller) return;
    callers[caller_count++] = caller;
    if (!dladdr( caller, &info ) || !info.dli_fname) return;
    print( "A %lx %s %lx\n", (long)caller, strrchr( info.dli_fname, '/' ) ? strrchr( info.dli_fname, '/' ) + 1 : info.dli_fname,
           (long)((const char *)caller - (const char *)info.dli_fbase) );
}

/* a move that was looked at twice is one */
static void got_message( const void *reply )
{
    const unsigned int *r = reply;     /* error, size, win, msg, wparam, lparam, type, x, y, time */
    long long time, cpu;
    unsigned int i;

    if (r[0] || r[3] != WM_MOUSEMOVE) return;
    if (last_key[0] == r[9] && last_key[1] == r[10] && last_key[2] == r[11]) return;
    memcpy( last_key, r + 9, sizeof(last_key) );
    time = now( CLOCK_MONOTONIC );
    cpu = now( CLOCK_THREAD_CPUTIME_ID );
    for (i = 0; i < 1024; i++) if (entries[i].count) name_caller( entries[i].caller );
    print( "M %lld %lld %lld %lld\n", time / 1000, (time - last_move) / 1000, (cpu - last_cpu) / 1000, time / 1000 - r[11] * 1000ll );
    for (i = 0; i < 1024; i++)
    {
        struct entry *e = entries + i;
        if (!e->count) continue;
        print( "%c %u %lx %u %lld %lld\n", e->kind, e->number, (long)e->caller, e->count, e->time / 1000, e->max / 1000 );
        e->count = 0;
    }
    entry_count = 0;
    if (time - last_flush > 200000000)
    {
        flush();
        last_flush = time;
    }
    last_move = now( CLOCK_MONOTONIC );    /* the writing does not count */
    last_cpu = now( CLOCK_THREAD_CPUTIME_ID );
}

static void *ntdll( const char *name )
{
    void *module = dlopen( "ntdll.so", RTLD_LAZY | RTLD_NOLOAD );
    return module ? dlsym( module, name ) : NULL;
}

/* From win32u.so and the drivers. ntdll.so uses its own directly, see write(). */
EXPORT unsigned int wine_server_call( void *request )
{
    static unsigned int (*next)( void * );
    unsigned int ret, number = *(unsigned int *)request;
    long long time;

    if (!next) next = ntdll( "wine_server_call" );
    if (!enter()) return next( request );
    time = now( CLOCK_MONOTONIC );
    ret = next( request );
    add( 'q', number, CALLER, now( CLOCK_MONOTONIC ) - time );
    if (number == get_message) got_message( request );
    leave();
    return ret;
}

/* the Unix side of Wine calls it like a function of Linux */
typedef unsigned int wait_func( unsigned int count, const void *handles, unsigned int type, unsigned char alertable, const void *timeout );

EXPORT unsigned int NtWaitForMultipleObjects( unsigned int count, const void *handles, unsigned int type, unsigned char alertable, const void *timeout )
{
    static wait_func *next;
    unsigned int ret;
    long long time;

    if (!next) next = ntdll( "NtWaitForMultipleObjects" );
    if (!enter()) return next( count, handles, type, alertable, timeout );
    time = now( CLOCK_MONOTONIC );
    /* a function of the program may run in it, then its requests are part of this */
    ret = next( count, handles, type, alertable, timeout );
    add( 'w', count, CALLER, now( CLOCK_MONOTONIC ) - time );
    leave();
    return ret;
}

static void sent( size_t size, const void *data )
{
    unsigned int number;
    if (size != REQUEST_SIZE || !data) return;
    memcpy( &number, data, sizeof(number) );
    if (number < REQ_LIMIT) pending = number + 1;
}

EXPORT ssize_t write( int fd, const void *data, size_t size )
{
    if (state == 2 && is_main == 2 && !inside) sent( size, data );
    return real_write( fd, data, size );
}

EXPORT ssize_t writev( int fd, const struct iovec *vec, int count )
{
    static ssize_t (*next)( int, const struct iovec *, int );
    if (!next) next = next_of( "writev" );
    if (state == 2 && is_main == 2 && !inside && count > 1) sent( vec[0].iov_len, vec[0].iov_base );
    return next( fd, vec, count );
}

EXPORT ssize_t read( int fd, void *data, size_t size )
{
    long long time;
    ssize_t ret;

    if (!enter()) return real_read( fd, data, size );
    time = now( CLOCK_MONOTONIC );
    ret = real_read( fd, data, size );
    time = now( CLOCK_MONOTONIC ) - time;
    if (pending) add( 'q', pending - 1, NULL, time );
    else add( 'p', 0, CALLER, time );
    pending = 0;
    leave();
    return ret;
}

EXPORT int ioctl( int fd, unsigned long code, ... )
{
    static int (*next)( int, unsigned long, void * );
    long long time;
    va_list args;
    void *data;
    int ret;

    va_start( args, code );
    data = va_arg( args, void * );
    va_end( args );
    if (!next) next = next_of( "ioctl" );
    if (!enter()) return next( fd, code, data );
    time = now( CLOCK_MONOTONIC );
    ret = next( fd, code, data );
    add( 'i', code, CALLER, now( CLOCK_MONOTONIC ) - time );
    leave();
    return ret;
}

EXPORT int nanosleep( const struct timespec *wait, struct timespec *left )
{
    static int (*next)( const struct timespec *, struct timespec * );
    long long time;
    int ret;

    if (!next) next = next_of( "nanosleep" );
    if (!enter()) return next( wait, left );
    time = now( CLOCK_MONOTONIC );
    ret = next( wait, left );
    add( 'n', 0, CALLER, now( CLOCK_MONOTONIC ) - time );
    leave();
    return ret;
}

EXPORT int poll( struct pollfd *fds, nfds_t count, int timeout )
{
    static int (*next)( struct pollfd *, nfds_t, int );
    long long time;
    int ret;

    if (!next) next = next_of( "poll" );
    if (reads_events)
    {
        time = now_us();
        if (reads_since && time - reads_since > 3000) event( "B %lld %lld\n", reads_since, time - reads_since );
        ret = next( fds, count, timeout );
        reads_since = now_us();
        return ret;
    }
    if (!enter()) return next( fds, count, timeout );
    time = now( CLOCK_MONOTONIC );
    ret = next( fds, count, timeout );
    add( 'p', 1, CALLER, now( CLOCK_MONOTONIC ) - time );
    leave();
    return ret;
}

/* futexes: critical sections, and waits of vkd3d-proton and DXVK. How many arguments there are depends on the number. All six are read and passed on, as syscall() of glibc
 * does it on x86_64: the ones that the caller did not give are whatever is in the registers and in one place of its stack, and the kernel does not look at them. */
EXPORT long syscall( long number, ... )
{
    static long (*next)( long, ... );
    long long time;
    va_list args;
    long a[6], ret;
    int i;

    va_start( args, number );
    for (i = 0; i < 6; i++) a[i] = va_arg( args, long );
    va_end( args );
    if (!next) next = next_of( "syscall" );
    if (!enter()) return next( number, a[0], a[1], a[2], a[3], a[4], a[5] );
    time = now( CLOCK_MONOTONIC );
    ret = next( number, a[0], a[1], a[2], a[3], a[4], a[5] );
    add( 's', number, CALLER, now( CLOCK_MONOTONIC ) - time );
    leave();
    return ret;
}

/* libwayland-client.so is not there when this file is loaded */
static void *wayland( const char *name )
{
    static void *module;
    if (!module) module = dlopen( "libwayland-client.so.0", RTLD_LAZY );
    return module ? dlsym( module, name ) : NULL;
}

static unsigned long driver_start, driver_end;    /* winewayland.so in memory */

static int find_driver( struct dl_phdr_info *info, size_t size, void *address )
{
    unsigned long start = info->dlpi_addr, end = start;
    int i;

    (void)size;
    for (i = 0; i < info->dlpi_phnum; i++)
        if (info->dlpi_phdr[i].p_type == PT_LOAD) end = start + info->dlpi_phdr[i].p_vaddr + info->dlpi_phdr[i].p_memsz;
    if ((unsigned long)address < start || (unsigned long)address >= end) return 0;
    driver_end = end;
    driver_start = start;
    return 1;
}

/* The functions of wl_pointer_listener: enter, leave, motion, and eight more up to version 9 of the protocol. A seat can lose its pointer and get another one, the driver uses
 * the same functions for it. */
static void (*pointer_listener[11])(void), (*hooked_listener[11])(void);

static void pointer_motion( void *data, void *pointer, unsigned int stamp, int x, int y )
{
    long long time = now_us();
    reads_events = 1;
    ((void (*)( void *, void *, unsigned int, int, int ))pointer_listener[2])( data, pointer, stamp, x, y );
    event( "E %lld %u %lld\n", time, stamp, now_us() - time );
}

EXPORT int wl_proxy_add_listener( void *proxy, void (**listener)(void), void *data )
{
    static int (*next)( void *, void (**)(void), void * );
    static const char *(*get_class)( void * );

    if (!next) next = wayland( "wl_proxy_add_listener" );
    if (!get_class) get_class = wayland( "wl_proxy_get_class" );
    if (state == 2 && !strcmp( get_class( proxy ), "wl_pointer" ))
    {
        if (!pointer_listener[2])
        {
            dl_iterate_phdr( find_driver, (void *)listener[2] );
            memcpy( pointer_listener, listener, sizeof(pointer_listener) );
            memcpy( hooked_listener, listener, sizeof(pointer_listener) );
            hooked_listener[2] = (void (*)(void))pointer_motion;
        }
        if (!memcmp( listener, pointer_listener, sizeof(pointer_listener) )) listener = hooked_listener;
        else event( "P %lld\n", now_us() );     /* moves of this one are not seen */
    }
    return next( proxy, listener, data );
}

/* wl_proxy_marshal_flags has a variable number of arguments. They are left as they are, only wl_surface.attach (request 1) is looked at. */
__attribute__((used,visibility("hidden"))) void *timeline_marshal;

__attribute__((used,visibility("hidden"))) void timeline_attach( void *proxy, const void *buffer )
{
    static const char *(*get_class)( void * );
    static unsigned int (*get_id)( void * );

    if (!timeline_marshal) __atomic_store_n( &timeline_marshal, wayland( "wl_proxy_marshal_flags" ), __ATOMIC_RELEASE );
    if (!buffer || state != 2) return;
    if (!get_class) get_class = wayland( "wl_proxy_get_class" );
    if (!get_id) get_id = wayland( "wl_proxy_get_id" );
    if (!strcmp( get_class( proxy ), "wl_surface" )) event( "I %lld %u %d\n", now_us(), get_id( proxy ), (int)gettid() );
}

__asm__( ".text\n.globl wl_proxy_marshal_flags\n.type wl_proxy_marshal_flags,@function\nwl_proxy_marshal_flags:\n"
         "cmpq $0,timeline_marshal(%rip)\nje 1f\ncmpl $1,%esi\nje 1f\njmp *timeline_marshal(%rip)\n"
         /* the first argument of the request itself is the sixth: the image. Other requests are not named here */
         "1:\npushq %rbp\nmovq %rsp,%rbp\npushq %rdi\npushq %rsi\npushq %rdx\npushq %rcx\npushq %r8\npushq %r9\npushq %rax\npushq %rax\n"
         "cmpl $1,%esi\nmovq %r9,%rsi\nje 2f\nxorl %esi,%esi\n2:\ncall timeline_attach\n"
         "popq %rax\npopq %rax\npopq %r9\npopq %r8\npopq %rcx\npopq %rdx\npopq %rsi\npopq %rdi\npopq %rbp\njmp *timeline_marshal(%rip)\n"
         ".size wl_proxy_marshal_flags,.-wl_proxy_marshal_flags\n" );

/* Who has the locks of winewayland.so. Each lock keeps the place that it gets first, one that finds it taken by another lock is not recorded. Only the thread that has the
 * lock writes to its place, others may read at the same time: change is odd while it is written. */
static struct { pthread_mutex_t *mutex; const void *caller; long long time; unsigned int change; } locks[256];

static void took( unsigned int i, pthread_mutex_t *mutex, const void *caller )
{
    pthread_mutex_t *expected = NULL;
    unsigned int change;

    if (__atomic_load_n( &locks[i].mutex, __ATOMIC_RELAXED ) != mutex
        && !__atomic_compare_exchange_n( &locks[i].mutex, &expected, mutex, 0, __ATOMIC_RELAXED, __ATOMIC_RELAXED )) return;
    change = __atomic_load_n( &locks[i].change, __ATOMIC_RELAXED );
    __atomic_store_n( &locks[i].change, change + 1, __ATOMIC_SEQ_CST );
    __atomic_store_n( &locks[i].caller, caller, __ATOMIC_SEQ_CST );
    __atomic_store_n( &locks[i].time, now_us(), __ATOMIC_SEQ_CST );
    __atomic_store_n( &locks[i].change, change + 2, __ATOMIC_SEQ_CST );
}

static const void *taken_by( unsigned int i, pthread_mutex_t *mutex, long long *time )
{
    unsigned int change = __atomic_load_n( &locks[i].change, __ATOMIC_SEQ_CST );
    const void *caller = __atomic_load_n( &locks[i].caller, __ATOMIC_SEQ_CST );

    *time = __atomic_load_n( &locks[i].time, __ATOMIC_SEQ_CST );
    if (!(change % 2) && change == __atomic_load_n( &locks[i].change, __ATOMIC_SEQ_CST ) && __atomic_load_n( &locks[i].mutex, __ATOMIC_RELAXED ) == mutex) return caller;
    *time = 0;
    return NULL;
}

EXPORT int pthread_mutex_lock( pthread_mutex_t *mutex )
{
    static int (*next)( pthread_mutex_t * );
    unsigned long caller = (unsigned long)CALLER;
    unsigned int i = ((unsigned long)mutex >> 3) % 256;
    const void *held_by;
    long long time, got, since;
    int ret, holder;

    if (!next) next = next_of( "pthread_mutex_lock" );
    if (caller < driver_start || caller >= driver_end) return next( mutex );
    if (!(ret = pthread_mutex_trylock( mutex )))
    {
        /* Taken again by the same thread: the first time counts. This and __owner below are internals of glibc, there is no other way to ask. */
        if (mutex->__data.__count <= 1) took( i, mutex, CALLER );
        return ret;
    }
    time = now_us();
    holder = __atomic_load_n( &mutex->__data.__owner, __ATOMIC_RELAXED );
    held_by = taken_by( i, mutex, &since );
    if ((ret = next( mutex ))) return ret;
    took( i, mutex, CALLER );
    got = now_us();
    if (got - time > 2000)
        event( "L %lld %lld %lx %d %lx %lld\n", time, got - time, caller - driver_start, holder,
               held_by ? (unsigned long)held_by - driver_start : 0, since ? got - since : 0 );
    return ret;
}
