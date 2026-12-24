/*
 * gles1_compat.h - OpenGL ES 1.1 (Common profile) API on top of desktop
 * OpenGL 2.1 (compatibility).
 *
 * Decompiled game code includes this header (directly, or via the
 * <GLES/gl.h> forwarding header in src/compat_include/) and keeps calling the
 * GLES1 names it was written against: glTranslatex, glVertexPointer(GL_FIXED),
 * glCompressedTexImage2D(GL_PALETTE8_RGBA8_OES) ...
 *
 * Every GLES1 entry point is #defined to a gles1_* function implemented in
 * gles1_compat.c. We deliberately do NOT export symbols named gl* so that we
 * never interpose on the system libGL / opengl32 exports; the real driver
 * functions are loaded at runtime through SDL_GL_GetProcAddress.
 *
 * What the shim does on top of plain forwarding:
 *   - 16.16 fixed-point scalar/vector/matrix args -> float  (x / 65536.0f)
 *   - GL_FIXED / GL_BYTE client arrays (unsupported by desktop GL) are
 *     converted to float scratch buffers inside glDrawArrays/glDrawElements
 *   - OES paletted textures and ETC1 are decoded in software to RGBA8/RGB8
 *   - the "default framebuffer" the game draws to is an offscreen FBO at the
 *     game's logical resolution; the platform letterbox-blits it to the window
 *   - glGet* answers ES-only queries (IMPLEMENTATION_COLOR_READ_*, client
 *     array pointers/types as the game set them)
 */
#ifndef INOTIA_GLES1_COMPAT_H
#define INOTIA_GLES1_COMPAT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------------------ */
/* Types (GLES 1.1 gl.h)                                                    */
/* ------------------------------------------------------------------------ */
typedef void          GLvoid;
typedef char          GLchar;
typedef unsigned int  GLenum;
typedef unsigned char GLboolean;
typedef unsigned int  GLbitfield;
typedef int8_t        GLbyte;
typedef short         GLshort;
typedef int           GLint;
typedef int           GLsizei;
typedef uint8_t       GLubyte;
typedef unsigned short GLushort;
typedef unsigned int  GLuint;
typedef float         GLfloat;
typedef float         GLclampf;
typedef int32_t       GLfixed;
typedef int32_t       GLclampx;
typedef intptr_t      GLintptr;
typedef intptr_t      GLsizeiptr;

/* ------------------------------------------------------------------------ */
/* Enums (values are identical in desktop GL, so most pass straight through) */
/* ------------------------------------------------------------------------ */
#define GL_FALSE 0
#define GL_TRUE  1

#define GL_DEPTH_BUFFER_BIT   0x00000100
#define GL_STENCIL_BUFFER_BIT 0x00000400
#define GL_COLOR_BUFFER_BIT   0x00004000

#define GL_POINTS         0x0000
#define GL_LINES          0x0001
#define GL_LINE_LOOP      0x0002
#define GL_LINE_STRIP     0x0003
#define GL_TRIANGLES      0x0004
#define GL_TRIANGLE_STRIP 0x0005
#define GL_TRIANGLE_FAN   0x0006

#define GL_NEVER    0x0200
#define GL_LESS     0x0201
#define GL_EQUAL    0x0202
#define GL_LEQUAL   0x0203
#define GL_GREATER  0x0204
#define GL_NOTEQUAL 0x0205
#define GL_GEQUAL   0x0206
#define GL_ALWAYS   0x0207

#define GL_ZERO                0
#define GL_ONE                 1
#define GL_SRC_COLOR           0x0300
#define GL_ONE_MINUS_SRC_COLOR 0x0301
#define GL_SRC_ALPHA           0x0302
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#define GL_DST_ALPHA           0x0304
#define GL_ONE_MINUS_DST_ALPHA 0x0305
#define GL_DST_COLOR           0x0306
#define GL_ONE_MINUS_DST_COLOR 0x0307
#define GL_SRC_ALPHA_SATURATE  0x0308

#define GL_CLIP_PLANE0 0x3000

#define GL_FRONT          0x0404
#define GL_BACK           0x0405
#define GL_FRONT_AND_BACK 0x0408

#define GL_FOG                      0x0B60
#define GL_LIGHTING                 0x0B50
#define GL_TEXTURE_2D               0x0DE1
#define GL_CULL_FACE                0x0B44
#define GL_ALPHA_TEST               0x0BC0
#define GL_BLEND                    0x0BE2
#define GL_COLOR_LOGIC_OP           0x0BF2
#define GL_DITHER                   0x0BD0
#define GL_STENCIL_TEST             0x0B90
#define GL_DEPTH_TEST               0x0B71
#define GL_POINT_SMOOTH             0x0B10
#define GL_LINE_SMOOTH              0x0B20
#define GL_SCISSOR_TEST             0x0C11
#define GL_COLOR_MATERIAL           0x0B57
#define GL_NORMALIZE                0x0BA1
#define GL_RESCALE_NORMAL           0x803A
#define GL_POLYGON_OFFSET_FILL      0x8037
#define GL_VERTEX_ARRAY             0x8074
#define GL_NORMAL_ARRAY             0x8075
#define GL_COLOR_ARRAY              0x8076
#define GL_TEXTURE_COORD_ARRAY      0x8078
#define GL_MULTISAMPLE              0x809D
#define GL_SAMPLE_ALPHA_TO_COVERAGE 0x809E
#define GL_SAMPLE_ALPHA_TO_ONE      0x809F
#define GL_SAMPLE_COVERAGE          0x80A0

#define GL_NO_ERROR          0
#define GL_INVALID_ENUM      0x0500
#define GL_INVALID_VALUE     0x0501
#define GL_INVALID_OPERATION 0x0502
#define GL_STACK_OVERFLOW    0x0503
#define GL_STACK_UNDERFLOW   0x0504
#define GL_OUT_OF_MEMORY     0x0505

#define GL_EXP         0x0800
#define GL_EXP2        0x0801
#define GL_FOG_DENSITY 0x0B62
#define GL_FOG_START   0x0B63
#define GL_FOG_END     0x0B64
#define GL_FOG_MODE    0x0B65
#define GL_FOG_COLOR   0x0B66

#define GL_CW  0x0900
#define GL_CCW 0x0901

#define GL_CURRENT_COLOR                  0x0B00
#define GL_CURRENT_NORMAL                 0x0B02
#define GL_CURRENT_TEXTURE_COORDS         0x0B03
#define GL_POINT_SIZE                     0x0B11
#define GL_POINT_SIZE_MIN                 0x8126
#define GL_POINT_SIZE_MAX                 0x8127
#define GL_POINT_FADE_THRESHOLD_SIZE      0x8128
#define GL_POINT_DISTANCE_ATTENUATION     0x8129
#define GL_SMOOTH_POINT_SIZE_RANGE        0x0B12
#define GL_LINE_WIDTH                     0x0B21
#define GL_SMOOTH_LINE_WIDTH_RANGE        0x0B22
#define GL_ALIASED_POINT_SIZE_RANGE       0x846D
#define GL_ALIASED_LINE_WIDTH_RANGE       0x846E
#define GL_CULL_FACE_MODE                 0x0B45
#define GL_FRONT_FACE                     0x0B46
#define GL_SHADE_MODEL                    0x0B54
#define GL_DEPTH_RANGE                    0x0B70
#define GL_DEPTH_WRITEMASK                0x0B72
#define GL_DEPTH_CLEAR_VALUE              0x0B73
#define GL_DEPTH_FUNC                     0x0B74
#define GL_STENCIL_CLEAR_VALUE            0x0B91
#define GL_STENCIL_FUNC                   0x0B92
#define GL_STENCIL_VALUE_MASK             0x0B93
#define GL_STENCIL_FAIL                   0x0B94
#define GL_STENCIL_PASS_DEPTH_FAIL        0x0B95
#define GL_STENCIL_PASS_DEPTH_PASS        0x0B96
#define GL_STENCIL_REF                    0x0B97
#define GL_STENCIL_WRITEMASK              0x0B98
#define GL_MATRIX_MODE                    0x0BA0
#define GL_VIEWPORT                       0x0BA2
#define GL_MODELVIEW_STACK_DEPTH          0x0BA3
#define GL_PROJECTION_STACK_DEPTH         0x0BA4
#define GL_TEXTURE_STACK_DEPTH            0x0BA5
#define GL_MODELVIEW_MATRIX               0x0BA6
#define GL_PROJECTION_MATRIX              0x0BA7
#define GL_TEXTURE_MATRIX                 0x0BA8
#define GL_ALPHA_TEST_FUNC                0x0BC1
#define GL_ALPHA_TEST_REF                 0x0BC2
#define GL_BLEND_DST                      0x0BE0
#define GL_BLEND_SRC                      0x0BE1
#define GL_LOGIC_OP_MODE                  0x0BF0
#define GL_SCISSOR_BOX                    0x0C10
#define GL_COLOR_CLEAR_VALUE              0x0C22
#define GL_COLOR_WRITEMASK                0x0C23
#define GL_UNPACK_ALIGNMENT               0x0CF5
#define GL_PACK_ALIGNMENT                 0x0D05
#define GL_MAX_LIGHTS                     0x0D31
#define GL_MAX_CLIP_PLANES                0x0D32
#define GL_MAX_TEXTURE_SIZE               0x0D33
#define GL_MAX_MODELVIEW_STACK_DEPTH      0x0D36
#define GL_MAX_PROJECTION_STACK_DEPTH     0x0D38
#define GL_MAX_TEXTURE_STACK_DEPTH        0x0D39
#define GL_MAX_VIEWPORT_DIMS              0x0D3A
#define GL_MAX_TEXTURE_UNITS              0x84E2
#define GL_SUBPIXEL_BITS                  0x0D50
#define GL_RED_BITS                       0x0D52
#define GL_GREEN_BITS                     0x0D53
#define GL_BLUE_BITS                      0x0D54
#define GL_ALPHA_BITS                     0x0D55
#define GL_DEPTH_BITS                     0x0D56
#define GL_STENCIL_BITS                   0x0D57
#define GL_POLYGON_OFFSET_UNITS           0x2A00
#define GL_POLYGON_OFFSET_FACTOR          0x8038
#define GL_TEXTURE_BINDING_2D             0x8069
#define GL_VERTEX_ARRAY_SIZE              0x807A
#define GL_VERTEX_ARRAY_TYPE              0x807B
#define GL_VERTEX_ARRAY_STRIDE            0x807C
#define GL_NORMAL_ARRAY_TYPE              0x807E
#define GL_NORMAL_ARRAY_STRIDE            0x807F
#define GL_COLOR_ARRAY_SIZE               0x8081
#define GL_COLOR_ARRAY_TYPE               0x8082
#define GL_COLOR_ARRAY_STRIDE             0x8083
#define GL_TEXTURE_COORD_ARRAY_SIZE       0x8088
#define GL_TEXTURE_COORD_ARRAY_TYPE       0x8089
#define GL_TEXTURE_COORD_ARRAY_STRIDE     0x808A
#define GL_VERTEX_ARRAY_POINTER           0x808E
#define GL_NORMAL_ARRAY_POINTER           0x808F
#define GL_COLOR_ARRAY_POINTER            0x8090
#define GL_TEXTURE_COORD_ARRAY_POINTER    0x8092
#define GL_SAMPLE_BUFFERS                 0x80A8
#define GL_SAMPLES                        0x80A9
#define GL_SAMPLE_COVERAGE_VALUE          0x80AA
#define GL_SAMPLE_COVERAGE_INVERT         0x80AB
#define GL_NUM_COMPRESSED_TEXTURE_FORMATS 0x86A2
#define GL_COMPRESSED_TEXTURE_FORMATS     0x86A3

#define GL_DONT_CARE 0x1100
#define GL_FASTEST   0x1101
#define GL_NICEST    0x1102
#define GL_PERSPECTIVE_CORRECTION_HINT 0x0C50
#define GL_POINT_SMOOTH_HINT           0x0C51
#define GL_LINE_SMOOTH_HINT            0x0C52
#define GL_FOG_HINT                    0x0C54
#define GL_GENERATE_MIPMAP_HINT        0x8192

#define GL_LIGHT_MODEL_AMBIENT  0x0B53
#define GL_LIGHT_MODEL_TWO_SIDE 0x0B52

#define GL_AMBIENT               0x1200
#define GL_DIFFUSE               0x1201
#define GL_SPECULAR              0x1202
#define GL_POSITION              0x1203
#define GL_SPOT_DIRECTION        0x1204
#define GL_SPOT_EXPONENT         0x1205
#define GL_SPOT_CUTOFF           0x1206
#define GL_CONSTANT_ATTENUATION  0x1207
#define GL_LINEAR_ATTENUATION    0x1208
#define GL_QUADRATIC_ATTENUATION 0x1209

#define GL_BYTE           0x1400
#define GL_UNSIGNED_BYTE  0x1401
#define GL_SHORT          0x1402
#define GL_UNSIGNED_SHORT 0x1403
#define GL_INT            0x1404 /* desktop only; used internally */
#define GL_UNSIGNED_INT   0x1405 /* OES_element_index_uint */
#define GL_FLOAT          0x1406
#define GL_FIXED          0x140C

#define GL_CLEAR         0x1500
#define GL_AND           0x1501
#define GL_AND_REVERSE   0x1502
#define GL_COPY          0x1503
#define GL_AND_INVERTED  0x1504
#define GL_NOOP          0x1505
#define GL_XOR           0x1506
#define GL_OR            0x1507
#define GL_NOR           0x1508
#define GL_EQUIV         0x1509
#define GL_INVERT        0x150A
#define GL_OR_REVERSE    0x150B
#define GL_COPY_INVERTED 0x150C
#define GL_OR_INVERTED   0x150D
#define GL_NAND          0x150E
#define GL_SET           0x150F

#define GL_EMISSION            0x1600
#define GL_SHININESS           0x1601
#define GL_AMBIENT_AND_DIFFUSE 0x1602

#define GL_MODELVIEW  0x1700
#define GL_PROJECTION 0x1701
#define GL_TEXTURE    0x1702

#define GL_ALPHA           0x1906
#define GL_RGB             0x1907
#define GL_RGBA            0x1908
#define GL_LUMINANCE       0x1909
#define GL_LUMINANCE_ALPHA 0x190A
#define GL_BGRA_EXT        0x80E1

#define GL_UNSIGNED_SHORT_4_4_4_4 0x8033
#define GL_UNSIGNED_SHORT_5_5_5_1 0x8034
#define GL_UNSIGNED_SHORT_5_6_5   0x8363

#define GL_FLAT   0x1D00
#define GL_SMOOTH 0x1D01

#define GL_KEEP    0x1E00
#define GL_REPLACE 0x1E01
#define GL_INCR    0x1E02
#define GL_DECR    0x1E03

#define GL_VENDOR     0x1F00
#define GL_RENDERER   0x1F01
#define GL_VERSION    0x1F02
#define GL_EXTENSIONS 0x1F03

#define GL_MODULATE         0x2100
#define GL_DECAL            0x2101
#define GL_ADD              0x0104
#define GL_TEXTURE_ENV_MODE  0x2200
#define GL_TEXTURE_ENV_COLOR 0x2201
#define GL_TEXTURE_ENV       0x2300

#define GL_NEAREST                0x2600
#define GL_LINEAR                 0x2601
#define GL_NEAREST_MIPMAP_NEAREST 0x2700
#define GL_LINEAR_MIPMAP_NEAREST  0x2701
#define GL_NEAREST_MIPMAP_LINEAR  0x2702
#define GL_LINEAR_MIPMAP_LINEAR   0x2703
#define GL_TEXTURE_MAG_FILTER     0x2800
#define GL_TEXTURE_MIN_FILTER     0x2801
#define GL_TEXTURE_WRAP_S         0x2802
#define GL_TEXTURE_WRAP_T         0x2803
#define GL_GENERATE_MIPMAP        0x8191
#define GL_REPEAT                 0x2901
#define GL_CLAMP_TO_EDGE          0x812F

#define GL_TEXTURE0             0x84C0
#define GL_TEXTURE1             0x84C1
#define GL_TEXTURE2             0x84C2
#define GL_TEXTURE3             0x84C3
#define GL_ACTIVE_TEXTURE        0x84E0
#define GL_CLIENT_ACTIVE_TEXTURE 0x84E1

#define GL_LIGHT0 0x4000
#define GL_LIGHT1 0x4001
#define GL_LIGHT2 0x4002
#define GL_LIGHT3 0x4003
#define GL_LIGHT4 0x4004
#define GL_LIGHT5 0x4005
#define GL_LIGHT6 0x4006
#define GL_LIGHT7 0x4007

#define GL_SUBTRACT       0x84E7
#define GL_COMBINE        0x8570
#define GL_COMBINE_RGB    0x8571
#define GL_COMBINE_ALPHA  0x8572
#define GL_RGB_SCALE      0x8573
#define GL_ADD_SIGNED     0x8574
#define GL_INTERPOLATE    0x8575
#define GL_CONSTANT       0x8576
#define GL_PRIMARY_COLOR  0x8577
#define GL_PREVIOUS       0x8578
#define GL_OPERAND0_RGB   0x8590
#define GL_OPERAND1_RGB   0x8591
#define GL_OPERAND2_RGB   0x8592
#define GL_OPERAND0_ALPHA 0x8598
#define GL_OPERAND1_ALPHA 0x8599
#define GL_OPERAND2_ALPHA 0x859A
#define GL_ALPHA_SCALE    0x0D1C
#define GL_SRC0_RGB       0x8580
#define GL_SRC1_RGB       0x8581
#define GL_SRC2_RGB       0x8582
#define GL_SRC0_ALPHA     0x8588
#define GL_SRC1_ALPHA     0x8589
#define GL_SRC2_ALPHA     0x858A
#define GL_DOT3_RGB       0x86AE
#define GL_DOT3_RGBA      0x86AF

/* OES extensions commonly found in GLES1 Android titles */
#define GL_PALETTE4_RGB8_OES     0x8B90
#define GL_PALETTE4_RGBA8_OES    0x8B91
#define GL_PALETTE4_R5_G6_B5_OES 0x8B92
#define GL_PALETTE4_RGBA4_OES    0x8B93
#define GL_PALETTE4_RGB5_A1_OES  0x8B94
#define GL_PALETTE8_RGB8_OES     0x8B95
#define GL_PALETTE8_RGBA8_OES    0x8B96
#define GL_PALETTE8_R5_G6_B5_OES 0x8B97
#define GL_PALETTE8_RGBA4_OES    0x8B98
#define GL_PALETTE8_RGB5_A1_OES  0x8B99
#define GL_ETC1_RGB8_OES         0x8D64
#define GL_COMPRESSED_RGB_PVRTC_4BPPV1_IMG  0x8C00
#define GL_COMPRESSED_RGB_PVRTC_2BPPV1_IMG  0x8C01
#define GL_COMPRESSED_RGBA_PVRTC_4BPPV1_IMG 0x8C02
#define GL_COMPRESSED_RGBA_PVRTC_2BPPV1_IMG 0x8C03
#define GL_IMPLEMENTATION_COLOR_READ_TYPE_OES   0x8B9A
#define GL_IMPLEMENTATION_COLOR_READ_FORMAT_OES 0x8B9B
#define GL_POINT_SPRITE_OES      0x8861
#define GL_COORD_REPLACE_OES     0x8862
#define GL_POINT_SIZE_ARRAY_OES  0x8B9C

/* ------------------------------------------------------------------------ */
/* Shim control API (used by src/platform, not by game code)                */
/* ------------------------------------------------------------------------ */
typedef void *(*gles1_getproc_fn)(const char *name);

/* Load desktop GL entry points. Returns 0 on success, -1 if a required
 * function is missing. Must be called with a current GL context. */
int  gles1_compat_init(gles1_getproc_fn getproc);
void gles1_compat_shutdown(void);

/* Create/resize the offscreen "ES default framebuffer" at the game's logical
 * resolution (RGBA8 + depth24/stencil8). Returns 1 if an FBO is in use,
 * 0 if FBOs are unavailable and the shim falls back to remapping
 * glViewport/glScissor onto the window. render_w x render_h: the pixels it
 * really has; what the game draws is scaled to them. */
int  gles1_backbuffer_setup(int logical_w, int logical_h, int render_w, int render_h);
/* Bind the game's render target. Call before running game rendering. */
void gles1_backbuffer_bind(void);
/* Letterbox the logical image into the window (window FB stays bound so the
 * caller can glReadPixels it before swapping). In fallback mode it only
 * updates the viewport mapping for the next frame. */
int  gles1_backbuffer_present(int window_w, int window_h, int linear_filter);
/* Logical->window mapping currently in effect (for input + screenshots). */
void gles1_get_letterbox(int *x, int *y, int *w, int *h);
/* Read RGBA8 pixels of the currently bound framebuffer (bottom-up rows). */
void gles1_read_pixels_rgba(int x, int y, int w, int h, void *out);
/* Info string from the driver: "vendor | renderer | version". */
const char *gles1_driver_info(void);

/* Fixed-point helpers */
#define GLES1_X2F(x) ((GLfloat)(x) * (1.0f / 65536.0f))
#define GLES1_F2X(f) ((GLfixed)((f) * 65536.0f))

/* ------------------------------------------------------------------------ */
/* GLES 1.1 entry points                                                    */
/* ------------------------------------------------------------------------ */
#define GLES1_FUNCS(X) \
  X(void, glActiveTexture, (GLenum texture)) \
  X(void, glAlphaFunc, (GLenum func, GLclampf ref)) \
  X(void, glAlphaFuncx, (GLenum func, GLclampx ref)) \
  X(void, glBindTexture, (GLenum target, GLuint texture)) \
  X(void, glBlendFunc, (GLenum sfactor, GLenum dfactor)) \
  X(void, glClear, (GLbitfield mask)) \
  X(void, glClearColor, (GLclampf r, GLclampf g, GLclampf b, GLclampf a)) \
  X(void, glClearColorx, (GLclampx r, GLclampx g, GLclampx b, GLclampx a)) \
  X(void, glClearDepthf, (GLclampf depth)) \
  X(void, glClearDepthx, (GLclampx depth)) \
  X(void, glClearStencil, (GLint s)) \
  X(void, glClientActiveTexture, (GLenum texture)) \
  X(void, glColor4f, (GLfloat r, GLfloat g, GLfloat b, GLfloat a)) \
  X(void, glColor4ub, (GLubyte r, GLubyte g, GLubyte b, GLubyte a)) \
  X(void, glColor4x, (GLfixed r, GLfixed g, GLfixed b, GLfixed a)) \
  X(void, glColorMask, (GLboolean r, GLboolean g, GLboolean b, GLboolean a)) \
  X(void, glColorPointer, (GLint size, GLenum type, GLsizei stride, const GLvoid *ptr)) \
  X(void, glCompressedTexImage2D, (GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLint border, GLsizei imageSize, const GLvoid *data)) \
  X(void, glCompressedTexSubImage2D, (GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLsizei imageSize, const GLvoid *data)) \
  X(void, glCopyTexImage2D, (GLenum target, GLint level, GLenum internalformat, GLint x, GLint y, GLsizei width, GLsizei height, GLint border)) \
  X(void, glCopyTexSubImage2D, (GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint x, GLint y, GLsizei width, GLsizei height)) \
  X(void, glCullFace, (GLenum mode)) \
  X(void, glDeleteTextures, (GLsizei n, const GLuint *textures)) \
  X(void, glDepthFunc, (GLenum func)) \
  X(void, glDepthMask, (GLboolean flag)) \
  X(void, glDepthRangef, (GLclampf zNear, GLclampf zFar)) \
  X(void, glDepthRangex, (GLclampx zNear, GLclampx zFar)) \
  X(void, glDisable, (GLenum cap)) \
  X(void, glDisableClientState, (GLenum array)) \
  X(void, glDrawArrays, (GLenum mode, GLint first, GLsizei count)) \
  X(void, glDrawElements, (GLenum mode, GLsizei count, GLenum type, const GLvoid *indices)) \
  X(void, glEnable, (GLenum cap)) \
  X(void, glEnableClientState, (GLenum array)) \
  X(void, glFinish, (void)) \
  X(void, glFlush, (void)) \
  X(void, glFogf, (GLenum pname, GLfloat param)) \
  X(void, glFogfv, (GLenum pname, const GLfloat *params)) \
  X(void, glFogx, (GLenum pname, GLfixed param)) \
  X(void, glFogxv, (GLenum pname, const GLfixed *params)) \
  X(void, glFrontFace, (GLenum mode)) \
  X(void, glFrustumf, (GLfloat l, GLfloat r, GLfloat b, GLfloat t, GLfloat n, GLfloat f)) \
  X(void, glFrustumx, (GLfixed l, GLfixed r, GLfixed b, GLfixed t, GLfixed n, GLfixed f)) \
  X(void, glGenTextures, (GLsizei n, GLuint *textures)) \
  X(GLenum, glGetError, (void)) \
  X(void, glGetBooleanv, (GLenum pname, GLboolean *params)) \
  X(void, glGetFixedv, (GLenum pname, GLfixed *params)) \
  X(void, glGetFloatv, (GLenum pname, GLfloat *params)) \
  X(void, glGetIntegerv, (GLenum pname, GLint *params)) \
  X(void, glGetPointerv, (GLenum pname, GLvoid **params)) \
  X(const GLubyte *, glGetString, (GLenum name)) \
  X(void, glHint, (GLenum target, GLenum mode)) \
  X(GLboolean, glIsEnabled, (GLenum cap)) \
  X(GLboolean, glIsTexture, (GLuint texture)) \
  X(void, glLightf, (GLenum light, GLenum pname, GLfloat param)) \
  X(void, glLightfv, (GLenum light, GLenum pname, const GLfloat *params)) \
  X(void, glLightx, (GLenum light, GLenum pname, GLfixed param)) \
  X(void, glLightxv, (GLenum light, GLenum pname, const GLfixed *params)) \
  X(void, glLightModelf, (GLenum pname, GLfloat param)) \
  X(void, glLightModelfv, (GLenum pname, const GLfloat *params)) \
  X(void, glLightModelx, (GLenum pname, GLfixed param)) \
  X(void, glLightModelxv, (GLenum pname, const GLfixed *params)) \
  X(void, glLineWidth, (GLfloat width)) \
  X(void, glLineWidthx, (GLfixed width)) \
  X(void, glLoadIdentity, (void)) \
  X(void, glLoadMatrixf, (const GLfloat *m)) \
  X(void, glLoadMatrixx, (const GLfixed *m)) \
  X(void, glLogicOp, (GLenum opcode)) \
  X(void, glMaterialf, (GLenum face, GLenum pname, GLfloat param)) \
  X(void, glMaterialfv, (GLenum face, GLenum pname, const GLfloat *params)) \
  X(void, glMaterialx, (GLenum face, GLenum pname, GLfixed param)) \
  X(void, glMaterialxv, (GLenum face, GLenum pname, const GLfixed *params)) \
  X(void, glMatrixMode, (GLenum mode)) \
  X(void, glMultMatrixf, (const GLfloat *m)) \
  X(void, glMultMatrixx, (const GLfixed *m)) \
  X(void, glMultiTexCoord4f, (GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q)) \
  X(void, glMultiTexCoord4x, (GLenum target, GLfixed s, GLfixed t, GLfixed r, GLfixed q)) \
  X(void, glNormal3f, (GLfloat nx, GLfloat ny, GLfloat nz)) \
  X(void, glNormal3x, (GLfixed nx, GLfixed ny, GLfixed nz)) \
  X(void, glNormalPointer, (GLenum type, GLsizei stride, const GLvoid *ptr)) \
  X(void, glOrthof, (GLfloat l, GLfloat r, GLfloat b, GLfloat t, GLfloat n, GLfloat f)) \
  X(void, glOrthox, (GLfixed l, GLfixed r, GLfixed b, GLfixed t, GLfixed n, GLfixed f)) \
  X(void, glPixelStorei, (GLenum pname, GLint param)) \
  X(void, glPointSize, (GLfloat size)) \
  X(void, glPointSizex, (GLfixed size)) \
  X(void, glPolygonOffset, (GLfloat factor, GLfloat units)) \
  X(void, glPolygonOffsetx, (GLfixed factor, GLfixed units)) \
  X(void, glPopMatrix, (void)) \
  X(void, glPushMatrix, (void)) \
  X(void, glReadPixels, (GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, GLvoid *pixels)) \
  X(void, glRotatef, (GLfloat angle, GLfloat x, GLfloat y, GLfloat z)) \
  X(void, glRotatex, (GLfixed angle, GLfixed x, GLfixed y, GLfixed z)) \
  X(void, glSampleCoverage, (GLclampf value, GLboolean invert)) \
  X(void, glSampleCoveragex, (GLclampx value, GLboolean invert)) \
  X(void, glScalef, (GLfloat x, GLfloat y, GLfloat z)) \
  X(void, glScalex, (GLfixed x, GLfixed y, GLfixed z)) \
  X(void, glScissor, (GLint x, GLint y, GLsizei width, GLsizei height)) \
  X(void, glShadeModel, (GLenum mode)) \
  X(void, glStencilFunc, (GLenum func, GLint ref, GLuint mask)) \
  X(void, glStencilMask, (GLuint mask)) \
  X(void, glStencilOp, (GLenum fail, GLenum zfail, GLenum zpass)) \
  X(void, glTexCoordPointer, (GLint size, GLenum type, GLsizei stride, const GLvoid *ptr)) \
  X(void, glTexEnvf, (GLenum target, GLenum pname, GLfloat param)) \
  X(void, glTexEnvfv, (GLenum target, GLenum pname, const GLfloat *params)) \
  X(void, glTexEnvi, (GLenum target, GLenum pname, GLint param)) \
  X(void, glTexEnvx, (GLenum target, GLenum pname, GLfixed param)) \
  X(void, glTexEnvxv, (GLenum target, GLenum pname, const GLfixed *params)) \
  X(void, glTexImage2D, (GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const GLvoid *pixels)) \
  X(void, glTexParameterf, (GLenum target, GLenum pname, GLfloat param)) \
  X(void, glTexParameteri, (GLenum target, GLenum pname, GLint param)) \
  X(void, glTexParameterx, (GLenum target, GLenum pname, GLfixed param)) \
  X(void, glTexSubImage2D, (GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const GLvoid *pixels)) \
  X(void, glTranslatef, (GLfloat x, GLfloat y, GLfloat z)) \
  X(void, glTranslatex, (GLfixed x, GLfixed y, GLfixed z)) \
  X(void, glVertexPointer, (GLint size, GLenum type, GLsizei stride, const GLvoid *ptr)) \
  X(void, glViewport, (GLint x, GLint y, GLsizei width, GLsizei height))

#define GLES1_DECLARE_(ret, name, params) ret gles1_##name params;
GLES1_FUNCS(GLES1_DECLARE_)
#undef GLES1_DECLARE_

/* Route GLES1 names to the shim (define GLES1_COMPAT_NO_REMAP to opt out,
 * e.g. inside the shim implementation itself). */
#ifndef GLES1_COMPAT_NO_REMAP
#define glActiveTexture gles1_glActiveTexture
#define glAlphaFunc gles1_glAlphaFunc
#define glAlphaFuncx gles1_glAlphaFuncx
#define glBindTexture gles1_glBindTexture
#define glBlendFunc gles1_glBlendFunc
#define glClear gles1_glClear
#define glClearColor gles1_glClearColor
#define glClearColorx gles1_glClearColorx
#define glClearDepthf gles1_glClearDepthf
#define glClearDepthx gles1_glClearDepthx
#define glClearStencil gles1_glClearStencil
#define glClientActiveTexture gles1_glClientActiveTexture
#define glColor4f gles1_glColor4f
#define glColor4ub gles1_glColor4ub
#define glColor4x gles1_glColor4x
#define glColorMask gles1_glColorMask
#define glColorPointer gles1_glColorPointer
#define glCompressedTexImage2D gles1_glCompressedTexImage2D
#define glCompressedTexSubImage2D gles1_glCompressedTexSubImage2D
#define glCopyTexImage2D gles1_glCopyTexImage2D
#define glCopyTexSubImage2D gles1_glCopyTexSubImage2D
#define glCullFace gles1_glCullFace
#define glDeleteTextures gles1_glDeleteTextures
#define glDepthFunc gles1_glDepthFunc
#define glDepthMask gles1_glDepthMask
#define glDepthRangef gles1_glDepthRangef
#define glDepthRangex gles1_glDepthRangex
#define glDisable gles1_glDisable
#define glDisableClientState gles1_glDisableClientState
#define glDrawArrays gles1_glDrawArrays
#define glDrawElements gles1_glDrawElements
#define glEnable gles1_glEnable
#define glEnableClientState gles1_glEnableClientState
#define glFinish gles1_glFinish
#define glFlush gles1_glFlush
#define glFogf gles1_glFogf
#define glFogfv gles1_glFogfv
#define glFogx gles1_glFogx
#define glFogxv gles1_glFogxv
#define glFrontFace gles1_glFrontFace
#define glFrustumf gles1_glFrustumf
#define glFrustumx gles1_glFrustumx
#define glGenTextures gles1_glGenTextures
#define glGetError gles1_glGetError
#define glGetBooleanv gles1_glGetBooleanv
#define glGetFixedv gles1_glGetFixedv
#define glGetFloatv gles1_glGetFloatv
#define glGetIntegerv gles1_glGetIntegerv
#define glGetPointerv gles1_glGetPointerv
#define glGetString gles1_glGetString
#define glHint gles1_glHint
#define glIsEnabled gles1_glIsEnabled
#define glIsTexture gles1_glIsTexture
#define glLightf gles1_glLightf
#define glLightfv gles1_glLightfv
#define glLightx gles1_glLightx
#define glLightxv gles1_glLightxv
#define glLightModelf gles1_glLightModelf
#define glLightModelfv gles1_glLightModelfv
#define glLightModelx gles1_glLightModelx
#define glLightModelxv gles1_glLightModelxv
#define glLineWidth gles1_glLineWidth
#define glLineWidthx gles1_glLineWidthx
#define glLoadIdentity gles1_glLoadIdentity
#define glLoadMatrixf gles1_glLoadMatrixf
#define glLoadMatrixx gles1_glLoadMatrixx
#define glLogicOp gles1_glLogicOp
#define glMaterialf gles1_glMaterialf
#define glMaterialfv gles1_glMaterialfv
#define glMaterialx gles1_glMaterialx
#define glMaterialxv gles1_glMaterialxv
#define glMatrixMode gles1_glMatrixMode
#define glMultMatrixf gles1_glMultMatrixf
#define glMultMatrixx gles1_glMultMatrixx
#define glMultiTexCoord4f gles1_glMultiTexCoord4f
#define glMultiTexCoord4x gles1_glMultiTexCoord4x
#define glNormal3f gles1_glNormal3f
#define glNormal3x gles1_glNormal3x
#define glNormalPointer gles1_glNormalPointer
#define glOrthof gles1_glOrthof
#define glOrthox gles1_glOrthox
#define glPixelStorei gles1_glPixelStorei
#define glPointSize gles1_glPointSize
#define glPointSizex gles1_glPointSizex
#define glPolygonOffset gles1_glPolygonOffset
#define glPolygonOffsetx gles1_glPolygonOffsetx
#define glPopMatrix gles1_glPopMatrix
#define glPushMatrix gles1_glPushMatrix
#define glReadPixels gles1_glReadPixels
#define glRotatef gles1_glRotatef
#define glRotatex gles1_glRotatex
#define glSampleCoverage gles1_glSampleCoverage
#define glSampleCoveragex gles1_glSampleCoveragex
#define glScalef gles1_glScalef
#define glScalex gles1_glScalex
#define glScissor gles1_glScissor
#define glShadeModel gles1_glShadeModel
#define glStencilFunc gles1_glStencilFunc
#define glStencilMask gles1_glStencilMask
#define glStencilOp gles1_glStencilOp
#define glTexCoordPointer gles1_glTexCoordPointer
#define glTexEnvf gles1_glTexEnvf
#define glTexEnvfv gles1_glTexEnvfv
#define glTexEnvi gles1_glTexEnvi
#define glTexEnvx gles1_glTexEnvx
#define glTexEnvxv gles1_glTexEnvxv
#define glTexImage2D gles1_glTexImage2D
#define glTexParameterf gles1_glTexParameterf
#define glTexParameteri gles1_glTexParameteri
#define glTexParameterx gles1_glTexParameterx
#define glTexSubImage2D gles1_glTexSubImage2D
#define glTranslatef gles1_glTranslatef
#define glTranslatex gles1_glTranslatex
#define glVertexPointer gles1_glVertexPointer
#define glViewport gles1_glViewport
#endif /* GLES1_COMPAT_NO_REMAP */

#ifdef __cplusplus
}
#endif

#endif /* INOTIA_GLES1_COMPAT_H */
