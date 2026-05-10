#version 330 core

layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec2 a_uv;

uniform mat4 u_view;
uniform mat4 u_proj;
uniform float u_height_scale;

out vec3 v_world_pos;
out vec2 v_uv;

void main() {
    vec3 wp = vec3(a_pos.x, a_pos.y * u_height_scale, a_pos.z);
    v_world_pos = wp;
    v_uv = a_uv;
    gl_Position = u_proj * u_view * vec4(wp, 1.0);
}
