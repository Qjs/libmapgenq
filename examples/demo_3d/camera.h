#ifndef MAPGENQ_DEMO3D_CAMERA_H
#define MAPGENQ_DEMO3D_CAMERA_H

typedef struct {
    float azimuth;     // radians, around world Y
    float elevation;   // radians, clamped to (-pi/2 + eps, pi/2 - eps)
    float distance;    // clamped to [min_distance, max_distance]
    float min_distance, max_distance;
    float target[3];   // look-at point
} OrbitCamera;

// Initialize with sane defaults for an [-1, 1] x [-1, 1] terrain extent.
void orbit_camera_init(OrbitCamera *c);

// Mouse drag (in pixels) rotates: dx -> azimuth, dy -> elevation.
void orbit_camera_drag(OrbitCamera *c, float dx_px, float dy_px);

// Scroll wheel zooms; positive = zoom in, negative = zoom out.
void orbit_camera_zoom(OrbitCamera *c, float scroll_delta);

// Compute eye position (world-space) from current spherical params.
void orbit_camera_eye(const OrbitCamera *c, float out_eye[3]);

// Build a 4x4 column-major view matrix (right-handed look-at).
void orbit_camera_view(const OrbitCamera *c, float out_m[16]);

// Build a 4x4 column-major perspective projection matrix.
// fovy in radians, aspect = w/h, near/far in world units.
void perspective_matrix(float fovy, float aspect, float znear, float zfar, float out_m[16]);

#endif
