#ifndef MAPGENQ_DEMO_PANEL_H
#define MAPGENQ_DEMO_PANEL_H

#include <mapgenq/mg.h>

typedef struct {
    bool show_wireframe;   // 3D demo only; ignored by 2D
    bool auto_regenerate;  // regenerate every frame a slider changes
} MgPanelState;

// Draws the controls inside the caller's igBegin/igEnd window.
// Returns true if the user changed any param that should trigger
// regeneration (or pressed the explicit "Redraw the Map" button).
bool mg_panel_draw_map_controls(Map *map, MgPanelState *state);

#endif
