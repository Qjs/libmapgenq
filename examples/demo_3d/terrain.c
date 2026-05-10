#include "terrain.h"
#include "shaders.h"

#include <SDL3/SDL.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* -------- Minimal GL types & enums (avoid <GL/gl.h> bloat) -------- */
typedef unsigned int   GLenum;
typedef unsigned int   GLuint;
typedef int            GLint;
typedef int            GLsizei;
typedef unsigned int   GLbitfield;
typedef float          GLfloat;
typedef unsigned char  GLboolean;
typedef char           GLchar;
typedef ptrdiff_t      GLsizeiptr;
typedef ptrdiff_t      GLintptr;

#define GL_FLOAT                          0x1406
#define GL_UNSIGNED_INT                   0x1405
#define GL_UNSIGNED_BYTE                  0x1401
#define GL_TRIANGLES                      0x0004
#define GL_ARRAY_BUFFER                   0x8892
#define GL_ELEMENT_ARRAY_BUFFER           0x8893
#define GL_STATIC_DRAW                    0x88E4
#define GL_DYNAMIC_DRAW                   0x88E8
#define GL_VERTEX_SHADER                  0x8B31
#define GL_FRAGMENT_SHADER                0x8B30
#define GL_COMPILE_STATUS                 0x8B81
#define GL_LINK_STATUS                    0x8B82
#define GL_INFO_LOG_LENGTH                0x8B84
#define GL_TEXTURE_2D                     0x0DE1
#define GL_TEXTURE0                       0x84C0
#define GL_TEXTURE_MIN_FILTER             0x2801
#define GL_TEXTURE_MAG_FILTER             0x2800
#define GL_TEXTURE_WRAP_S                 0x2802
#define GL_TEXTURE_WRAP_T                 0x2803
#define GL_LINEAR                         0x2601
#define GL_CLAMP_TO_EDGE                  0x812F
#define GL_RGBA                           0x1908
#define GL_DEPTH_TEST                     0x0B71
#define GL_LESS                           0x0201
#define GL_COLOR_BUFFER_BIT               0x00004000
#define GL_DEPTH_BUFFER_BIT               0x00000100
#define GL_FRONT_AND_BACK                 0x0408
#define GL_LINE                           0x1B01
#define GL_FILL                           0x1B02
#define GL_FALSE                          0
#define GL_TRUE                           1

/* -------- Function pointer table -------- */
#define GL_FUNCS(X) \
    X(void,  glClear,                  (GLbitfield)) \
    X(void,  glClearColor,             (GLfloat, GLfloat, GLfloat, GLfloat)) \
    X(void,  glViewport,               (GLint, GLint, GLsizei, GLsizei)) \
    X(void,  glEnable,                 (GLenum)) \
    X(void,  glDisable,                (GLenum)) \
    X(void,  glDepthFunc,              (GLenum)) \
    X(void,  glPolygonMode,            (GLenum, GLenum)) \
    X(void,  glDrawElements,           (GLenum, GLsizei, GLenum, const void*)) \
    X(GLuint,glCreateShader,           (GLenum)) \
    X(void,  glShaderSource,           (GLuint, GLsizei, const GLchar* const*, const GLint*)) \
    X(void,  glCompileShader,          (GLuint)) \
    X(void,  glGetShaderiv,            (GLuint, GLenum, GLint*)) \
    X(void,  glGetShaderInfoLog,       (GLuint, GLsizei, GLsizei*, GLchar*)) \
    X(void,  glDeleteShader,           (GLuint)) \
    X(GLuint,glCreateProgram,          (void)) \
    X(void,  glAttachShader,           (GLuint, GLuint)) \
    X(void,  glLinkProgram,            (GLuint)) \
    X(void,  glGetProgramiv,           (GLuint, GLenum, GLint*)) \
    X(void,  glGetProgramInfoLog,      (GLuint, GLsizei, GLsizei*, GLchar*)) \
    X(void,  glUseProgram,             (GLuint)) \
    X(void,  glDeleteProgram,          (GLuint)) \
    X(GLint, glGetUniformLocation,     (GLuint, const GLchar*)) \
    X(void,  glUniform1i,              (GLint, GLint)) \
    X(void,  glUniform1f,              (GLint, GLfloat)) \
    X(void,  glUniform3f,              (GLint, GLfloat, GLfloat, GLfloat)) \
    X(void,  glUniformMatrix4fv,       (GLint, GLsizei, GLboolean, const GLfloat*)) \
    X(void,  glGenVertexArrays,        (GLsizei, GLuint*)) \
    X(void,  glBindVertexArray,        (GLuint)) \
    X(void,  glDeleteVertexArrays,     (GLsizei, const GLuint*)) \
    X(void,  glGenBuffers,             (GLsizei, GLuint*)) \
    X(void,  glBindBuffer,             (GLenum, GLuint)) \
    X(void,  glBufferData,             (GLenum, GLsizeiptr, const void*, GLenum)) \
    X(void,  glBufferSubData,          (GLenum, GLintptr, GLsizeiptr, const void*)) \
    X(void,  glDeleteBuffers,          (GLsizei, const GLuint*)) \
    X(void,  glVertexAttribPointer,    (GLuint, GLint, GLenum, GLboolean, GLsizei, const void*)) \
    X(void,  glEnableVertexAttribArray,(GLuint)) \
    X(void,  glGenTextures,            (GLsizei, GLuint*)) \
    X(void,  glBindTexture,            (GLenum, GLuint)) \
    X(void,  glTexImage2D,             (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*)) \
    X(void,  glTexSubImage2D,          (GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void*)) \
    X(void,  glTexParameteri,          (GLenum, GLenum, GLint)) \
    X(void,  glActiveTexture,          (GLenum)) \
    X(void,  glDeleteTextures,         (GLsizei, const GLuint*))

#define DECL_FN(ret, name, args) typedef ret (*PFN_##name) args; static PFN_##name name;
GL_FUNCS(DECL_FN)
#undef DECL_FN

int terrain_load_gl(void) {
#define LOAD_FN(ret, name, args) \
    name = (PFN_##name)SDL_GL_GetProcAddress(#name); \
    if (!name) { fprintf(stderr, "GL load failed: %s\n", #name); return 0; }
    GL_FUNCS(LOAD_FN)
#undef LOAD_FN
    return 1;
}

/* -------- Terrain object -------- */
struct Terrain {
    unsigned grid_n;
    unsigned vert_count;
    unsigned index_count;
    GLuint vao, vbo, ibo, tex;
    float *verts; /* layout: x, y, z, u, v -> 5 floats per vertex */
};

static void build_grid(Terrain *t) {
    const unsigned N = t->grid_n;
    t->vert_count  = N * N;
    t->index_count = (N - 1) * (N - 1) * 6;
    t->verts = (float *)calloc((size_t)t->vert_count * 5, sizeof(float));

    /* Lay out grid in [-1, 1] x [-1, 1] on the X/Z plane. y starts at 0. */
    for (unsigned y = 0; y < N; y++) {
        for (unsigned x = 0; x < N; x++) {
            float fx = (float)x / (float)(N - 1);
            float fy = (float)y / (float)(N - 1);
            float *v = &t->verts[(y * N + x) * 5];
            v[0] = fx * 2.0f - 1.0f;
            v[1] = 0.0f;
            v[2] = fy * 2.0f - 1.0f;
            v[3] = fx;
            v[4] = fy;
        }
    }

    unsigned *idx = (unsigned *)malloc((size_t)t->index_count * sizeof(unsigned));
    unsigned k = 0;
    for (unsigned y = 0; y + 1 < N; y++) {
        for (unsigned x = 0; x + 1 < N; x++) {
            unsigned a = y * N + x;
            unsigned b = a + 1;
            unsigned c = a + N;
            unsigned d = c + 1;
            idx[k++] = a; idx[k++] = c; idx[k++] = b;
            idx[k++] = b; idx[k++] = c; idx[k++] = d;
        }
    }

    glGenVertexArrays(1, &t->vao);
    glBindVertexArray(t->vao);

    glGenBuffers(1, &t->vbo);
    glBindBuffer(GL_ARRAY_BUFFER, t->vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)t->vert_count * 5 * sizeof(float)),
                 t->verts, GL_DYNAMIC_DRAW);

    glGenBuffers(1, &t->ibo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, t->ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)((size_t)t->index_count * sizeof(unsigned)),
                 idx, GL_STATIC_DRAW);
    free(idx);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, (GLsizei)(5 * sizeof(float)), (const void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, (GLsizei)(5 * sizeof(float)),
                          (const void *)(3 * sizeof(float)));

    glBindVertexArray(0);
}

Terrain *terrain_create(unsigned grid_n) {
    if (grid_n < 2) return NULL;
    Terrain *t = (Terrain *)calloc(1, sizeof(*t));
    if (!t) return NULL;
    t->grid_n = grid_n;
    build_grid(t);

    glGenTextures(1, &t->tex);
    glBindTexture(GL_TEXTURE_2D, t->tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S,    GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T,    GL_CLAMP_TO_EDGE);
    return t;
}

void terrain_destroy(Terrain *t) {
    if (!t) return;
    glDeleteTextures(1, &t->tex);
    glDeleteBuffers(1, &t->vbo);
    glDeleteBuffers(1, &t->ibo);
    glDeleteVertexArrays(1, &t->vao);
    free(t->verts);
    free(t);
}

void terrain_upload_heights(Terrain *t, const float *heights) {
    const unsigned N = t->grid_n;
    for (unsigned i = 0; i < N * N; i++) {
        t->verts[i * 5 + 1] = heights[i];
    }
    glBindBuffer(GL_ARRAY_BUFFER, t->vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0,
                    (GLsizeiptr)((size_t)t->vert_count * 5 * sizeof(float)), t->verts);
}

void terrain_upload_raster(Terrain *t, const Map *map) {
    glBindTexture(GL_TEXTURE_2D, t->tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                 (GLsizei)map->params.raster_w, (GLsizei)map->params.raster_h, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, map->pixels);
}

void terrain_draw(const Terrain *t, int wireframe) {
    glBindVertexArray(t->vao);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, t->tex);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDrawElements(GL_TRIANGLES, (GLsizei)t->index_count, GL_UNSIGNED_INT, NULL);
    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glDrawElements(GL_TRIANGLES, (GLsizei)t->index_count, GL_UNSIGNED_INT, NULL);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
    glBindVertexArray(0);
}

static GLuint compile_shader(GLenum stage, const char *src) {
    GLuint s = glCreateShader(stage);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    GLint ok = GL_FALSE;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048] = {0};
        glGetShaderInfoLog(s, sizeof(log), NULL, log);
        fprintf(stderr, "shader compile failed:\n%s\n", log);
        glDeleteShader(s);
        return 0;
    }
    return s;
}

unsigned terrain_make_program(void) {
    GLuint vs = compile_shader(GL_VERTEX_SHADER,   TERRAIN_VERT_SRC);
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, TERRAIN_FRAG_SRC);
    if (!vs || !fs) return 0;
    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok = GL_FALSE;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048] = {0};
        glGetProgramInfoLog(p, sizeof(log), NULL, log);
        fprintf(stderr, "program link failed:\n%s\n", log);
        glDeleteProgram(p);
        return 0;
    }
    return p;
}

void terrain_lookup_uniforms(unsigned program, TerrainUniforms *out) {
    out->u_view         = glGetUniformLocation(program, "u_view");
    out->u_proj         = glGetUniformLocation(program, "u_proj");
    out->u_height_scale = glGetUniformLocation(program, "u_height_scale");
    out->u_raster       = glGetUniformLocation(program, "u_raster");
    out->u_light_dir    = glGetUniformLocation(program, "u_light_dir");
    out->u_wireframe    = glGetUniformLocation(program, "u_wireframe");
}
