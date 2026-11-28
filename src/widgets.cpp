#include "widgets.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "imgui_stdlib.h"

#include <cfloat>

namespace ui {

namespace {

ImU32 withAlpha(ImU32 color, int alpha) {
    return (color & ~IM_COL32_A_MASK) |
           (static_cast<ImU32>(std::clamp(alpha, 0, 255)) << IM_COL32_A_SHIFT);
}

int daysInMonth(int year, int month) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2) {
        const bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
        return leap ? 29 : 28;
    }
    return days[std::clamp(month, 1, 12) - 1];
}

int weekdayOfFirst(int year, int month) {
    static const int offsets[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    int y = year;
    if (month < 3) {
        --y;
    }
    // 0 = Sunday ... 6 = Saturday
    const int sunday_based = (y + y / 4 - y / 100 + y / 400 + offsets[month - 1] + 1) % 7;
    return (sunday_based + 6) % 7; // 0 = Monday
}

const char* monthName(int month) {
    static const char* names[] = {"January", "February", "March",     "April",   "May",      "June",
                                  "July",    "August",   "September", "October", "November", "December"};
    return names[std::clamp(month, 1, 12) - 1];
}

void fieldFrame(ImDrawList* draw_list, ImVec2 min, ImVec2 max, float rounding, const Theme& theme,
                bool hovered, bool focused, bool error, bool fill, bool light) {
    ImU32 border = 0;
    if (error) {
        border = theme.colors.error;
    } else if (light) {
        border = focused ? IM_COL32(38, 38, 38, 235)
                         : (hovered ? IM_COL32(122, 122, 122, 230)
                                    : IM_COL32(182, 182, 182, 170));
    } else {
        border = focused ? theme.colors.accent
                         : (hovered ? theme.colors.border_hover : theme.colors.border);
    }
    if (fill) {
        ImU32 background = (hovered || focused) ? theme.colors.surface_hover : theme.colors.surface;
        draw_list->AddRectFilled(min, max, background, rounding);
    }
    draw_list->AddRect(min, max, border, rounding, 0, focused ? 1.5f : 1.0f);
}

bool miniNav(ImDrawList* draw_list, const char* id, ImVec2 position, ImVec2 size, const char* glyph,
             ImFont* font, const Theme& theme) {
    ImGui::PushID(id);
    ImGui::SetCursorScreenPos(position);
    const bool pressed = ImGui::InvisibleButton("##nav", size);
    const bool hovered = ImGui::IsItemHovered();
    if (hovered) {
        draw_list->AddRectFilled(position, position + size, theme.colors.surface_hover, 3.0f);
    }
    const ImVec2 text_size = measure(font, glyph);
    text(draw_list, font,
         ImVec2(position.x + (size.x - text_size.x) * 0.5f,
                position.y + (size.y - font->LegacySize) * 0.5f),
         hovered ? theme.colors.text : theme.colors.text_muted, glyph);
    ImGui::PopID();
    return pressed;
}

} // namespace

void text(ImDrawList* draw_list, ImFont* font, ImVec2 position, ImU32 color, const std::string& value) {
    if (font) {
        draw_list->AddText(font, font->LegacySize, position, color, value.c_str());
    }
}

void textCentered(ImDrawList* draw_list, ImFont* font, float center_x, float top, ImU32 color,
                  const std::string& value) {
    const ImVec2 size = measure(font, value);
    text(draw_list, font, ImVec2(center_x - size.x * 0.5f, top), color, value);
}

ImVec2 measure(ImFont* font, const std::string& value) {
    if (!font) {
        return ImVec2(0, 0);
    }
    return font->CalcTextSizeA(font->LegacySize, FLT_MAX, 0.0f, value.c_str());
}

bool link(const char* id, ImFont* font, const std::string& label, ImVec2 position, ImU32 color,
          ImU32 hover_color) {
    ImGui::PushID(id);
    const ImVec2 size = measure(font, label);
    ImGui::SetCursorScreenPos(position);
    const bool pressed = ImGui::InvisibleButton("##link", ImVec2(std::max(size.x, 1.0f),
                                                                 std::max(size.y, 1.0f)));
    const bool hovered = ImGui::IsItemHovered();
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    text(draw_list, font, position, hovered ? hover_color : color, label);
    if (hovered) {
        draw_list->AddLine(ImVec2(position.x, position.y + size.y - 1.0f),
                           ImVec2(position.x + size.x, position.y + size.y - 1.0f),
                           hover_color, 1.0f);
    }
    ImGui::PopID();
    return pressed;
}

bool inputField(const char* id, std::string& value, const char* hint, ImTextureID icon,
                bool password, float width, float height, ImFont* font, const Theme& theme,
                const std::string& error, bool disabled, bool light) {
    ImGui::PushID(id);

    if (disabled) {
        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 size(width, height);
        ImGui::Dummy(size);
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        const ImU32 background = light ? IM_COL32(205, 205, 205, 255) : theme.colors.surface;
        const ImU32 border = light ? IM_COL32(165, 165, 165, 180)
                                   : withAlpha(theme.colors.border, 60);
        draw_list->AddRectFilled(min, min + size, background, 2.0f);
        draw_list->AddRect(min, min + size, border, 2.0f, 0, 1.0f);
        text(draw_list, font,
             ImVec2(min.x + height * 0.28f, min.y + (height - font->LegacySize) * 0.5f),
             light ? IM_COL32(120, 120, 120, 255) : theme.colors.text_faint, hint ? hint : "");
        ImGui::PopID();
        return false;
    }

    ImGui::PushFont(font, font->LegacySize);
    const float pad_y = std::max(0.0f, (height - font->LegacySize) * 0.5f);
    const float pad_x = icon ? height * 0.80f : height * 0.30f;

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(pad_x, pad_y));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 2.0f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg,
                          light ? IM_COL32(217, 217, 217, 255) : theme.colors.surface);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered,
                          light ? IM_COL32(228, 228, 228, 255) : theme.colors.surface_hover);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive,
                          light ? IM_COL32(228, 228, 228, 255) : theme.colors.surface_hover);
    ImGui::PushStyleColor(ImGuiCol_Text,
                          light ? IM_COL32(16, 16, 16, 255) : theme.colors.text);
    ImGui::PushStyleColor(ImGuiCol_TextDisabled,
                          light ? IM_COL32(98, 98, 98, 255) : theme.colors.text_faint);
    ImGui::SetNextItemWidth(width);

    const ImGuiInputTextFlags flags = password ? ImGuiInputTextFlags_Password : 0;
    const bool changed = ImGui::InputTextWithHint("##field", hint ? hint : "", &value, flags);

    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();
    const bool hovered = ImGui::IsItemHovered();
    const bool focused = ImGui::IsItemActive() ||
                         (ImGui::IsItemFocused() && ImGui::GetIO().NavVisible);

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    fieldFrame(draw_list, min, max, 2.0f, theme, hovered, focused, !error.empty(), false, light);

    if (icon) {
        const float icon_size = height * 0.42f;
        const ImVec2 icon_min(min.x + height * 0.24f, min.y + (height - icon_size) * 0.5f);
        draw_list->AddImage(icon, icon_min, icon_min + ImVec2(icon_size, icon_size),
                            ImVec2(0, 0), ImVec2(1, 1), IM_COL32(190, 190, 190, 235));
    }

    if (!error.empty() && hovered) {
        ImGui::SetTooltip("%s", error.c_str());
    }

    ImGui::PopStyleColor(5);
    ImGui::PopStyleVar(3);
    ImGui::PopFont();
    ImGui::PopID();
    return changed;
}

bool button(const char* id, const char* label, ImFont* font, ImVec2 size, const Theme& theme,
            bool primary, float rounding) {
    ImGui::PushID(id);
    const ImVec2 min = ImGui::GetCursorScreenPos();
    const bool pressed = ImGui::InvisibleButton("##button", size);
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImU32 fill = 0;
    ImU32 border = 0;
    ImU32 label_color = 0;
    if (primary) {
        fill = held ? theme.colors.button : (hovered ? theme.colors.button_hover : theme.colors.button);
        label_color = theme.colors.button_text;
    } else {
        fill = (hovered || held) ? theme.colors.surface_hover : theme.colors.surface;
        border = hovered ? theme.colors.border_hover : theme.colors.border;
        label_color = theme.colors.text;
    }

    draw_list->AddRectFilled(min, min + size, fill, rounding);
    if (!primary) {
        draw_list->AddRect(min, min + size, border, rounding, 0, 1.0f);
    }

    const ImVec2 text_size = measure(font, label);
    text(draw_list, font,
         ImVec2(min.x + (size.x - text_size.x) * 0.5f,
                min.y + (size.y - font->LegacySize) * 0.5f - font->LegacySize * 0.02f),
         label_color, label);

    ImGui::PopID();
    return pressed;
}

bool selectField(const char* id, const std::string& preview, bool placeholder, float width,
                 float height, ImFont* font, const Theme& theme, const std::string& error) {
    ImGui::PushID(id);
    const ImVec2 min = ImGui::GetCursorScreenPos();
    const ImVec2 size(width, height);
    const bool clicked = ImGui::InvisibleButton("##select", size);
    const bool hovered = ImGui::IsItemHovered();
    const bool focused = ImGui::IsItemActive() ||
                         (ImGui::IsItemFocused() && ImGui::GetIO().NavVisible);

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    fieldFrame(draw_list, min, min + size, 2.0f, theme, hovered, focused, !error.empty(), true,
               false);
    const ImVec2 preview_size = measure(font, preview);
    text(draw_list, font,
         ImVec2(min.x + (width - preview_size.x) * 0.5f,
                min.y + (height - font->LegacySize) * 0.5f),
         placeholder ? theme.colors.text_muted : theme.colors.text, preview);
    chevronDown(draw_list,
                ImVec2(min.x + width - height * 0.55f, min.y + height * 0.5f),
                height * 0.18f, theme.colors.text_muted, std::max(1.0f, height * 0.042f));

    if (!error.empty() && hovered) {
        ImGui::SetTooltip("%s", error.c_str());
    }
    ImGui::PopID();
    return clicked;
}

bool calendarPopup(const char* id, ImVec2 field_position, float field_height, int& year, int& month,
                   int& day, bool& has_date, const Fonts& fonts, const Theme& theme, float scale) {
    if (!has_date) {
        year = std::clamp(year, 1900, 2100);
        month = std::clamp(month, 1, 12);
        day = std::clamp(day, 1, 28);
    }
    year = std::clamp(year, 1900, 2100);
    month = std::clamp(month, 1, 12);

    const float cell_w = 27.0f * scale;
    const float cell_h = 24.0f * scale;
    const float padding = 10.0f * scale;
    const float width = cell_w * 7.0f + padding * 2.0f;
    const float header_h = 26.0f * scale;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(padding, padding));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 6.0f * scale);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, theme.colors.surface_raised);
    ImGui::PushStyleColor(ImGuiCol_Border, theme.colors.border);

    ImGui::SetNextWindowPos(ImVec2(field_position.x, field_position.y + field_height + 4.0f * scale));
    ImGui::SetNextWindowSize(ImVec2(width, 0.0f));
    if (!ImGui::BeginPopup(id)) {
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(4);
        return false;
    }

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    const ImVec2 origin = ImGui::GetCursorScreenPos();

    // Header: year back, month back, label, month forward, year forward.
    const float nav_w = 24.0f * scale;
    const float label_w = width - padding * 2.0f - nav_w * 4.0f;
    ImVec2 nav_pos = origin;
    if (miniNav(draw_list, "yback", nav_pos, ImVec2(nav_w, header_h), "<<", fonts.sans_small, theme)) {
        year = std::max(1900, year - 1);
    }
    nav_pos.x += nav_w;
    if (miniNav(draw_list, "mback", nav_pos, ImVec2(nav_w, header_h), "<", fonts.sans_small, theme)) {
        if (--month < 1) {
            month = 12;
            year = std::max(1900, year - 1);
        }
    }
    nav_pos.x += nav_w;

    char header[32];
    std::snprintf(header, sizeof(header), "%s %d", monthName(month), year);
    textCentered(draw_list, fonts.serif_body, nav_pos.x + label_w * 0.5f,
                 nav_pos.y + (header_h - fonts.serif_body->LegacySize) * 0.5f, theme.colors.text, header);

    nav_pos.x += label_w;
    if (miniNav(draw_list, "mnext", nav_pos, ImVec2(nav_w, header_h), ">", fonts.sans_small, theme)) {
        if (++month > 12) {
            month = 1;
            year = std::min(2100, year + 1);
        }
    }
    nav_pos.x += nav_w;
    if (miniNav(draw_list, "ynext", nav_pos, ImVec2(nav_w, header_h), ">>", fonts.sans_small, theme)) {
        year = std::min(2100, year + 1);
    }

    ImGui::SetCursorScreenPos(ImVec2(origin.x, origin.y + header_h + 4.0f * scale));

    static const char* weekdays[] = {"Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"};
    const ImVec2 grid_origin = ImGui::GetCursorScreenPos();
    for (int i = 0; i < 7; ++i) {
        const ImVec2 label_size = measure(fonts.sans_small, weekdays[i]);
        text(draw_list, fonts.sans_small,
             ImVec2(grid_origin.x + static_cast<float>(i) * cell_w + (cell_w - label_size.x) * 0.5f,
                    grid_origin.y + (cell_h - fonts.sans_small->LegacySize) * 0.5f),
             theme.colors.text_faint, weekdays[i]);
    }

    const float grid_top = grid_origin.y + cell_h;
    const int first_weekday = weekdayOfFirst(year, month);
    const int total_days = daysInMonth(year, month);
    bool changed = false;

    for (int row = 0; row < 6; ++row) {
        for (int col = 0; col < 7; ++col) {
            const int index = row * 7 + col;
            const int date_number = index - first_weekday + 1;
            if (date_number < 1 || date_number > total_days) {
                continue;
            }

            const ImVec2 cell_min(grid_origin.x + col * cell_w, grid_top + row * cell_h);
            const ImVec2 cell_size(cell_w, cell_h);
            const ImVec2 cell_max = cell_min + cell_size;

            ImGui::PushID(index);
            ImGui::SetCursorScreenPos(cell_min);
            const bool pressed = ImGui::InvisibleButton("##day", cell_size);
            const bool hovered = ImGui::IsItemHovered();
            ImGui::PopID();

            const bool selected = has_date && day == date_number;
            if (selected) {
                draw_list->AddCircleFilled(ImVec2((cell_min.x + cell_max.x) * 0.5f,
                                                  (cell_min.y + cell_max.y) * 0.5f),
                                           std::min(cell_w, cell_h) * 0.40f, theme.colors.accent);
            } else if (hovered) {
                draw_list->AddRectFilled(cell_min + ImVec2(1.0f, 1.0f),
                                         cell_max - ImVec2(1.0f, 1.0f),
                                         theme.colors.surface_hover, 3.0f);
            }

            char label[4];
            std::snprintf(label, sizeof(label), "%d", date_number);
            const ImVec2 label_size = measure(fonts.sans_small, label);
            text(draw_list, fonts.sans_small,
                 ImVec2(cell_min.x + (cell_w - label_size.x) * 0.5f,
                        cell_min.y + (cell_h - fonts.sans_small->LegacySize) * 0.5f),
                 selected ? theme.colors.button_text : theme.colors.text, label);

            if (pressed) {
                day = date_number;
                has_date = true;
                changed = true;
                ImGui::CloseCurrentPopup();
            }
        }
    }

    ImGui::Dummy(ImVec2(width - padding * 2.0f, grid_top - origin.y + 6.0f * cell_h + 2.0f * scale));
    ImGui::EndPopup();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(4);
    return changed;
}

void avatar(ImDrawList* draw_list, ImVec2 min, ImVec2 max, const Texture& texture,
            const Theme& theme, float scale) {
    const float rounding = 2.0f * scale;
    draw_list->AddRectFilled(min, max, IM_COL32(22, 22, 22, 255), rounding);

    draw_list->PushClipRect(min, max, true);
    if (texture.valid()) {
        const float box_w = max.x - min.x;
        const float box_h = max.y - min.y;
        const float image_w = static_cast<float>(texture.width);
        const float image_h = static_cast<float>(texture.height);
        const float factor = std::max(box_w / image_w, box_h / image_h);
        const ImVec2 draw_size(image_w * factor, image_h * factor);
        const ImVec2 draw_min(min.x + (box_w - draw_size.x) * 0.5f,
                              min.y + (box_h - draw_size.y) * 0.5f);
        draw_list->AddImage(texture.id(), draw_min, draw_min + draw_size);
    } else {
        const ImVec2 center((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
        const float box_w = max.x - min.x;
        const float box_h = max.y - min.y;
        const float head_radius = box_w * 0.15f;
        const ImU32 silhouette = IM_COL32(88, 88, 88, 255);
        draw_list->AddCircleFilled(ImVec2(center.x, min.y + box_h * 0.32f), head_radius, silhouette, 48);
        const float shoulder_w = box_w * 0.62f;
        const float shoulder_h = box_h * 0.36f;
        const ImVec2 shoulder_min(center.x - shoulder_w * 0.5f, max.y - shoulder_h - box_h * 0.02f);
        const ImVec2 shoulder_max(center.x + shoulder_w * 0.5f, max.y);
        draw_list->AddRectFilled(shoulder_min, shoulder_max, silhouette, shoulder_w * 0.40f,
                                 ImDrawFlags_RoundCornersTop);
    }
    draw_list->PopClipRect();

    draw_list->AddRect(min, max, theme.colors.border_hover, rounding, 0, 1.0f);
}

void softShadow(ImDrawList* draw_list, ImVec2 min, ImVec2 max, float rounding, float spread,
                int layers) {
    layers = std::max(1, layers);
    for (int i = layers; i >= 1; --i) {
        const float grow = spread * (static_cast<float>(i) / static_cast<float>(layers));
        const int alpha = 3 + static_cast<int>((1.0f - static_cast<float>(i) / layers) * 10.0f);
        draw_list->AddRectFilled(min - ImVec2(grow, grow), max + ImVec2(grow, grow),
                                 IM_COL32(0, 0, 0, alpha), rounding + grow);
    }
}

void chevronDown(ImDrawList* draw_list, ImVec2 center, float size, ImU32 color, float thickness) {
    draw_list->AddLine(ImVec2(center.x - size, center.y - size * 0.45f),
                       ImVec2(center.x, center.y + size * 0.55f), color, thickness);
    draw_list->AddLine(ImVec2(center.x, center.y + size * 0.55f),
                       ImVec2(center.x + size, center.y - size * 0.45f), color, thickness);
}

} // namespace ui
