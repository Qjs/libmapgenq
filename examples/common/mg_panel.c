#include "mg_panel.h"

#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"

bool mg_panel_draw_map_controls(Map *map, MgPanelState *state) {
    bool changed = false;
    bool regenerate_now = false;
    MapParams *p = &map->params;

    igSeparatorText("Cartographer's Table");

    int seed_i = (int)p->seed;
    if (igSliderInt("Seed", &seed_i, 0, 1000, "%d", 0)) {
        p->seed = (u32)seed_i; changed = true;
    }

    int sites_i = (int)p->site_count;
    if (igSliderInt("Sites", &sites_i, 100, 20000, "%d", 0)) {
        p->site_count = (u32)sites_i; changed = true;
    }

    if (igSliderFloat("Noise Freq", &p->noise_freq, 0.5f, 10.0f, "%.1f", 0))
        changed = true;
    if (igSliderInt("Octaves", &p->noise_octaves, 1, 8, "%d", 0))
        changed = true;
    if (igSliderFloat("Noise Gain", &p->noise_gain, 0.1f, 0.9f, "%.2f", 0))
        changed = true;
    if (igSliderFloat("Radial Falloff", &p->radial_falloff, 0.0f, 3.0f, "%.2f", 0))
        changed = true;
    if (igSliderFloat("Radial Power", &p->radial_power, 0.5f, 5.0f, "%.1f", 0))
        changed = true;
    if (igSliderFloat("Land Threshold", &p->land_threshold, -0.5f, 0.5f, "%.2f", 0))
        changed = true;

    igSeparatorText("Waterways");
    int rivers_i = (int)p->num_rivers;
    if (igSliderInt("Num Rivers", &rivers_i, 0, 50, "%d", 0)) {
        p->num_rivers = (u32)rivers_i; changed = true;
    }
    if (igSliderFloat("River Min Elev", &p->river_min_elev, 0.2f, 0.9f, "%.2f", 0))
        changed = true;

    igSeparatorText("Peaks & Valleys");
    if (igSliderFloat("Elev Gamma", &p->elevation_gamma, 0.2f, 3.0f, "%.2f", 0))
        changed = true;
    if (igSliderFloat("Snow Threshold", &p->snow_threshold, 0.3f, 1.0f, "%.2f", 0))
        changed = true;

    igSeparatorText("View");
    igCheckbox("Auto-regenerate", &state->auto_regenerate);
    igCheckbox("Wireframe (3D only)", &state->show_wireframe);

    igSpacing();
    if (igButton("Redraw the Map", (ImVec2_c){0, 0}))
        regenerate_now = true;

    return regenerate_now || (changed && state->auto_regenerate);
}
