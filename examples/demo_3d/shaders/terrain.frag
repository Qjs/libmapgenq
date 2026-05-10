#version 330 core

in vec3 v_world_pos;
in vec2 v_uv;

uniform sampler2D u_raster;
uniform vec3 u_light_dir;
uniform int  u_wireframe;

out vec4 frag_color;

void main() {
    if (u_wireframe == 1) {
        frag_color = vec4(0.05, 0.05, 0.05, 1.0);
        return;
    }
    vec3 dx = dFdx(v_world_pos);
    vec3 dy = dFdy(v_world_pos);
    vec3 n  = normalize(cross(dx, dy));
    if (n.y < 0.0) n = -n;

    vec3 albedo = texture(u_raster, v_uv).rgb;
    float lambert = max(dot(n, -u_light_dir), 0.0);
    float ambient = 0.35;
    vec3 lit = albedo * (ambient + (1.0 - ambient) * lambert);
    frag_color = vec4(lit, 1.0);
}
