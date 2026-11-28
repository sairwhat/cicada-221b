#pragma once

#include <string>

#include "assets.h"
#include "imgui.h"
#include "theme.h"

namespace ui {

void text(ImDrawList* draw_list, ImFont* font, ImVec2 position, ImU32 color, const std::string& value);
void textCentered(ImDrawList* draw_list, ImFont* font, float center_x, float top, ImU32 color,
                  const std::string& value);
ImVec2 measure(ImFont* font, const std::string& value);

bool link(const char* id, ImFont* font, const std::string& label, ImVec2 position, ImU32 color,
          ImU32 hover_color);

bool inputField(const char* id, std::string& value, const char* hint, ImTextureID icon,
                bool password, float width, float height, ImFont* font, const Theme& theme,
                const std::string& error = std::string(), bool disabled = false,
                bool light = false);

bool button(const char* id, const char* label, ImFont* font, ImVec2 size, const Theme& theme,
            bool primary = true, float rounding = 2.0f);

bool selectField(const char* id, const std::string& preview, bool placeholder, float width,
                 float height, ImFont* font, const Theme& theme,
                 const std::string& error = std::string());

// Draws the calendar popup. The caller opens the popup with ImGui::OpenPopup(id).
bool calendarPopup(const char* id, ImVec2 field_position, float field_height, int& year, int& month,
                   int& day, bool& has_date, const Fonts& fonts, const Theme& theme, float scale);

void avatar(ImDrawList* draw_list, ImVec2 min, ImVec2 max, const Texture& texture,
            const Theme& theme, float scale);
void softShadow(ImDrawList* draw_list, ImVec2 min, ImVec2 max, float rounding, float spread,
                int layers = 14);

void chevronDown(ImDrawList* draw_list, ImVec2 center, float size, ImU32 color, float thickness);

} // namespace ui
