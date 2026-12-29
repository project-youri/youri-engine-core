// Stand-in for GLEW on Android: the engine includes <GL/glew.h> everywhere. Maps it to OpenGL ES 3.x.
// Desktop-only enums/functions the engine uses are added here as the probe reports them.
#pragma once
#if __has_include(<GLES3/gl32.h>)
#include <GLES3/gl32.h>
#else
#include <GLES3/gl31.h>
#endif
#include <GLES2/gl2ext.h>
#define GLEW_OK 0
#define GLEW_VERSION_3_3 1
static inline int glewInit() { return GLEW_OK; }
static inline const unsigned char* glewGetErrorString(int) { return (const unsigned char*)"ok"; }
#ifndef GL_CLAMP_TO_BORDER
#define GL_CLAMP_TO_BORDER GL_CLAMP_TO_BORDER_EXT
#endif
#ifndef GL_BGRA
#define GL_BGRA GL_BGRA_EXT
#endif

// ---- desktop-GL names the engine uses that GLES lacks (kept here, not patched into the engine) ----
#ifndef GL_FRAMEBUFFER_SRGB
#define GL_FRAMEBUFFER_SRGB 0x8DB9            // = GL_FRAMEBUFFER_SRGB_EXT; harmless if the driver ignores it
#endif
#ifndef GL_DEPTH_CLEAR_VALUE
#define GL_DEPTH_CLEAR_VALUE 0x0B73
#endif
typedef double GLdouble;
typedef double GLclampd;
// ES cannot query the clear depth; the engine only restores it afterwards, and WE always clears to 1.
static inline void glGetDoublev(GLenum pname, GLdouble* out) {
    if (pname == GL_DEPTH_CLEAR_VALUE) { *out = 1.0; return; }
    GLfloat f = 0; glGetFloatv(pname, &f); *out = f;
}

// glMapBuffer (read-back of pixel buffers): ES only has glMapBufferRange.
static inline void* glMapBuffer(GLenum target, GLenum /*access*/) {
    GLint size = 0; glGetBufferParameteriv(target, GL_BUFFER_SIZE, &size);
    return glMapBufferRange(target, 0, size, GL_MAP_READ_BIT);
}
#ifndef GL_READ_ONLY
#define GL_READ_ONLY 0x88B8
#endif
// Not available in ES: the engine checks DepthRange::supported() before relying on it.
static inline void glClipControl(GLenum, GLenum) {}
#ifndef GL_LOWER_LEFT
#define GL_LOWER_LEFT 0x8CA1
#endif
#ifndef GL_ZERO_TO_ONE
#define GL_ZERO_TO_ONE 0x935F
#endif
static inline void glClearDepth(GLclampd d) { glClearDepthf((GLfloat)d); }
#ifndef GL_RGBA16
#define GL_RGBA16 0x805B                      // GL_EXT_texture_norm16 (GL_RGBA16_EXT)
#endif
#ifndef GL_RGBA16_SNORM
#define GL_RGBA16_SNORM 0x8F9B                // GL_EXT_texture_norm16
#endif
