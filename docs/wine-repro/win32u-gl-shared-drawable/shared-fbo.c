/* Several threads, each with its own OpenGL context of one share group, present the same framebuffer object one after another, and end at the same
 * time. No Wine is needed. This is what win32u does when threads without a context call SwapBuffers().
 *   shared-fbo shared|own ROUNDS
 * shared: all use the framebuffer object of the first context by its name. OpenGL doesn't share these between contexts, Mesa does.
 * own: each thread makes its own one around the same textures.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#define GL_GLEXT_PROTOTYPES
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static EGLDisplay display;
static EGLConfig config;
static EGLContext root;
static GLuint fbo, textures[2];
static int shared, known, errors;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_barrier_t barrier;

static EGLContext create( EGLContext share )
{
    static const EGLint attribs[] = {EGL_CONTEXT_MAJOR_VERSION, 4, EGL_CONTEXT_MINOR_VERSION, 5, EGL_NONE};
    return eglCreateContext( display, config, share, attribs );
}

static void *thread( void *arg )
{
    EGLContext ctx;
    GLuint mine = 0;
    int i;

    eglBindAPI( EGL_OPENGL_API ); /* counts for one thread */
    if (!(ctx = create( root )) || !eglMakeCurrent( display, EGL_NO_SURFACE, EGL_NO_SURFACE, ctx )) { printf( "INVALID no context\n" ); exit( 2 ); }
    if (shared) { mine = fbo; if (glIsFramebuffer( fbo )) __sync_fetch_and_add( &known, 1 ); }
    else glGenFramebuffers( 1, &mine );
    pthread_barrier_wait( &barrier );
    for (i = 0; i < 20; i++)
    {
        GLuint to, image, swap;
        pthread_mutex_lock( &lock );
        glBindFramebuffer( GL_READ_FRAMEBUFFER, mine );
        swap = textures[0]; textures[0] = textures[1]; textures[1] = swap;
        glFramebufferTexture( GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, textures[0], 0 );
        glFramebufferTexture( GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, textures[1], 0 );
        glGenFramebuffers( 1, &to );
        glBindFramebuffer( GL_DRAW_FRAMEBUFFER, to );
        glGenTextures( 1, &image );
        glBindTexture( GL_TEXTURE_2D, image );
        glTexStorage2D( GL_TEXTURE_2D, 1, GL_RGBA8, 400, 300 );
        glFramebufferTexture( GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, image, 0 );
        glReadBuffer( GL_COLOR_ATTACHMENT0 );
        glBlitFramebuffer( 0, 0, 400, 300, 0, 0, 400, 300, GL_COLOR_BUFFER_BIT, GL_NEAREST );
        glDeleteTextures( 1, &image );
        glDeleteFramebuffers( 1, &to );
        glFinish();
        if (glGetError()) __sync_fetch_and_add( &errors, 1 );
        pthread_mutex_unlock( &lock );
    }
    pthread_barrier_wait( &barrier );
    eglMakeCurrent( display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT );
    eglDestroyContext( display, ctx );
    return NULL;
}

int main( int argc, char **argv )
{
    PFNEGLGETPLATFORMDISPLAYEXTPROC get = (void *)eglGetProcAddress( "eglGetPlatformDisplayEXT" );
    static const EGLint want[] = {EGL_SURFACE_TYPE, 0, EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_NONE};
    int rounds = argc > 2 ? atoi( argv[2] ) : 100, round, i;
    EGLint count;

    shared = argc < 2 || !strcmp( argv[1], "shared" );
    display = get( EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL );
    if (!eglInitialize( display, NULL, NULL ) || !eglBindAPI( EGL_OPENGL_API ) ||
        !eglChooseConfig( display, want, &config, 1, &count ) || !count) { printf( "INVALID no display\n" ); return 2; }
    for (round = 0; round < rounds; round++)
    {
        pthread_t threads[4];
        EGLContext first;
        root = create( NULL );
        first = create( root );
        eglMakeCurrent( display, EGL_NO_SURFACE, EGL_NO_SURFACE, first );
        glGenTextures( 2, textures );
        for (i = 0; i < 2; i++) { glBindTexture( GL_TEXTURE_2D, textures[i] ); glTexStorage2D( GL_TEXTURE_2D, 1, GL_RGBA8, 400, 300 ); }
        glGenFramebuffers( 1, &fbo );
        glBindFramebuffer( GL_FRAMEBUFFER, fbo );
        for (i = 0; i < 2; i++) glFramebufferTexture( GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, textures[i], 0 );
        glClear( GL_COLOR_BUFFER_BIT );
        glFinish();
        pthread_barrier_init( &barrier, NULL, 4 );
        for (i = 0; i < 4; i++) pthread_create( &threads[i], NULL, thread, NULL );
        for (i = 0; i < 4; i++) pthread_join( threads[i], NULL );
        glDeleteFramebuffers( 1, &fbo );
        glDeleteTextures( 2, textures );
        eglMakeCurrent( display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT );
        eglDestroyContext( display, first );
        eglDestroyContext( display, root );
    }
    printf( "%s rounds=%d the name is known in %d of %d contexts, errors=%d\n", shared ? "shared" : "own", round, known, rounds * 4, errors );
    return 0;
}
