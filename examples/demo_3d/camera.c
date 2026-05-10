#include "camera.h"
#include <math.h>

static const float PI = 3.14159265358979323846f;
static const float ELEV_EPS = 0.01f;

static void v3_sub(const float a[3], const float b[3], float o[3]) {
    o[0]=a[0]-b[0]; o[1]=a[1]-b[1]; o[2]=a[2]-b[2];
}
static void v3_norm(float v[3]) {
    float l = sqrtf(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);
    if (l > 1e-8f) { v[0]/=l; v[1]/=l; v[2]/=l; }
}
static void v3_cross(const float a[3], const float b[3], float o[3]) {
    o[0] = a[1]*b[2] - a[2]*b[1];
    o[1] = a[2]*b[0] - a[0]*b[2];
    o[2] = a[0]*b[1] - a[1]*b[0];
}
static float v3_dot(const float a[3], const float b[3]) {
    return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
}

void orbit_camera_init(OrbitCamera *c) {
    c->azimuth      = PI * 0.25f;
    c->elevation    = PI * 0.30f;
    c->distance     = 2.5f;
    c->min_distance = 0.4f;
    c->max_distance = 8.0f;
    c->target[0] = 0.0f; c->target[1] = 0.0f; c->target[2] = 0.0f;
}

void orbit_camera_drag(OrbitCamera *c, float dx_px, float dy_px) {
    const float k = 0.005f; // radians per pixel
    c->azimuth   += dx_px * k;
    c->elevation += dy_px * k;
    if (c->elevation >  PI*0.5f - ELEV_EPS) c->elevation =  PI*0.5f - ELEV_EPS;
    if (c->elevation < -PI*0.5f + ELEV_EPS) c->elevation = -PI*0.5f + ELEV_EPS;
}

void orbit_camera_zoom(OrbitCamera *c, float scroll_delta) {
    float factor = (scroll_delta > 0.0f) ? 0.9f : 1.1f;
    int n = (int)fabsf(scroll_delta);
    if (n < 1) n = 1;
    for (int i = 0; i < n; i++) c->distance *= factor;
    if (c->distance < c->min_distance) c->distance = c->min_distance;
    if (c->distance > c->max_distance) c->distance = c->max_distance;
}

void orbit_camera_eye(const OrbitCamera *c, float out_eye[3]) {
    float ce = cosf(c->elevation), se = sinf(c->elevation);
    float ca = cosf(c->azimuth),   sa = sinf(c->azimuth);
    out_eye[0] = c->target[0] + c->distance * ce * sa;
    out_eye[1] = c->target[1] + c->distance * se;
    out_eye[2] = c->target[2] + c->distance * ce * ca;
}

void orbit_camera_view(const OrbitCamera *c, float out_m[16]) {
    float eye[3]; orbit_camera_eye(c, eye);
    float up[3] = {0.0f, 1.0f, 0.0f};

    float f[3]; v3_sub(c->target, eye, f); v3_norm(f);
    float s[3]; v3_cross(f, up, s); v3_norm(s);
    float u[3]; v3_cross(s, f, u);

    out_m[0] =  s[0]; out_m[4] =  s[1]; out_m[8]  =  s[2]; out_m[12] = -v3_dot(s, eye);
    out_m[1] =  u[0]; out_m[5] =  u[1]; out_m[9]  =  u[2]; out_m[13] = -v3_dot(u, eye);
    out_m[2] = -f[0]; out_m[6] = -f[1]; out_m[10] = -f[2]; out_m[14] =  v3_dot(f, eye);
    out_m[3] =  0.0f; out_m[7] =  0.0f; out_m[11] =  0.0f; out_m[15] =  1.0f;
}

void perspective_matrix(float fovy, float aspect, float znear, float zfar, float out_m[16]) {
    float f = 1.0f / tanf(fovy * 0.5f);
    for (int i = 0; i < 16; i++) out_m[i] = 0.0f;
    out_m[0]  = f / aspect;
    out_m[5]  = f;
    out_m[10] = (zfar + znear) / (znear - zfar);
    out_m[11] = -1.0f;
    out_m[14] = (2.0f * zfar * znear) / (znear - zfar);
}
