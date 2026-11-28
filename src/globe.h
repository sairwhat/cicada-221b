#pragma once

#include "imgui.h"
#include "theme.h"

// Draws the neon wireframe globe used across the auth pages.
// `alpha` lets a page fade the globe into the background.
void drawGlobe(ImDrawList* draw_list, ImVec2 center, float radius, float time_seconds,
               const GlobeConfig& config, float alpha = 1.0f);
