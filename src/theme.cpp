#include "theme.h"

#include <filesystem>
#include <fstream>

#include "json.hpp"

namespace {

using json = nlohmann::json;

float component(const json& value, std::size_t index, float fallback) {
    if (!value.is_array() || value.size() <= index || !value[index].is_number()) {
        return fallback;
    }
    float v = value[index].get<float>();
    if (v > 1.0f) {
        v /= 255.0f;
    }
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

ImU32 color(const json& theme, const char* key, ImU32 fallback) {
    if (!theme.contains(key)) {
        return fallback;
    }
    const json& value = theme.at(key);
    const ImU32 def = fallback;
    auto channel = [&](std::size_t index, int shift) {
        float f = component(value, index, static_cast<float>((def >> shift) & 0xFF) / 255.0f);
        return static_cast<int>(f * 255.0f + 0.5f);
    };
    return IM_COL32(channel(0, IM_COL32_R_SHIFT),
                    channel(1, IM_COL32_G_SHIFT),
                    channel(2, IM_COL32_B_SHIFT),
                    channel(3, IM_COL32_A_SHIFT));
}

std::string str(const json& node, const char* key, const std::string& fallback) {
    if (node.contains(key) && node.at(key).is_string()) {
        return node.at(key).get<std::string>();
    }
    return fallback;
}

int integer(const json& node, const char* key, int fallback) {
    if (node.contains(key) && node.at(key).is_number_integer()) {
        return node.at(key).get<int>();
    }
    return fallback;
}

float number(const json& node, const char* key, float fallback) {
    if (node.contains(key) && node.at(key).is_number()) {
        return node.at(key).get<float>();
    }
    return fallback;
}

ImVec4 vec4(const json& node, const char* key, const ImVec4& fallback) {
    if (!node.contains(key)) {
        return fallback;
    }
    const json& value = node.at(key);
    return ImVec4(component(value, 0, fallback.x),
                  component(value, 1, fallback.y),
                  component(value, 2, fallback.z),
                  component(value, 3, fallback.w));
}

ImFont* addFont(const std::string& path, float pixels, ImFont* fallback) {
    if (path.empty() || !std::filesystem::exists(path)) {
        return fallback;
    }
    ImFontConfig config;
    config.OversampleH = 2;
    config.OversampleV = 2;
    config.PixelSnapH = false;
    if (ImFont* font = ImGui::GetIO().Fonts->AddFontFromFileTTF(path.c_str(), pixels, &config)) {
        return font;
    }
    return fallback;
}

} // namespace

Theme loadTheme(const std::string& path) {
    Theme theme;
    try {
        std::ifstream input(path);
        if (!input.is_open()) {
            return theme;
        }
        json root;
        input >> root;

        if (root.contains("app") && root.at("app").is_object()) {
            const json& app = root.at("app");
            theme.app.title = str(app, "title", theme.app.title);
            theme.app.design_width = integer(app, "design_width", theme.app.design_width);
            theme.app.design_height = integer(app, "design_height", theme.app.design_height);
            theme.app.min_width = integer(app, "min_width", theme.app.min_width);
            theme.app.min_height = integer(app, "min_height", theme.app.min_height);
        }

        if (root.contains("theme") && root.at("theme").is_object()) {
            const json& t = root.at("theme");
            ThemeColors defaults;
            theme.colors.background = color(t, "background", defaults.background);
            theme.colors.surface = color(t, "surface", defaults.surface);
            theme.colors.surface_hover = color(t, "surface_hover", defaults.surface_hover);
            theme.colors.surface_raised = color(t, "surface_raised", defaults.surface_raised);
            theme.colors.border = color(t, "border", defaults.border);
            theme.colors.border_hover = color(t, "border_hover", defaults.border_hover);
            theme.colors.text = color(t, "text", defaults.text);
            theme.colors.text_muted = color(t, "text_muted", defaults.text_muted);
            theme.colors.text_faint = color(t, "text_faint", defaults.text_faint);
            theme.colors.accent = color(t, "accent", defaults.accent);
            theme.colors.button = color(t, "button", defaults.button);
            theme.colors.button_hover = color(t, "button_hover", defaults.button_hover);
            theme.colors.button_text = color(t, "button_text", defaults.button_text);
            theme.colors.error = color(t, "error", defaults.error);
            theme.colors.success = color(t, "success", defaults.success);
            theme.colors.card_border = color(t, "card_border", defaults.card_border);
            theme.colors.card_border_hover =
                color(t, "card_border_hover", defaults.card_border_hover);
        }

        if (root.contains("globe") && root.at("globe").is_object()) {
            const json& g = root.at("globe");
            theme.globe.meridians = integer(g, "meridians", theme.globe.meridians);
            theme.globe.parallels = integer(g, "parallels", theme.globe.parallels);
            theme.globe.segments = integer(g, "segments", theme.globe.segments);
            theme.globe.speed = number(g, "speed", theme.globe.speed);
            theme.globe.thickness = number(g, "thickness", theme.globe.thickness);
            theme.globe.glow = number(g, "glow", theme.globe.glow);
            theme.globe.color = vec4(g, "color", theme.globe.color);
        }

        if (root.contains("typography") && root.at("typography").is_object()) {
            const json& t = root.at("typography");
            theme.typography.serif = str(t, "serif", theme.typography.serif);
            theme.typography.serif_bold = str(t, "serif_bold", theme.typography.serif_bold);
            theme.typography.sans = str(t, "sans", theme.typography.sans);
            theme.typography.sans_regular = str(t, "sans_regular", theme.typography.sans_regular);
            theme.typography.sans_bold = str(t, "sans_bold", theme.typography.sans_bold);
            theme.typography.mono = str(t, "mono", theme.typography.mono);
        }
    } catch (...) {
        // A broken config should never prevent the auth pages from opening.
    }
    return theme;
}

void applyThemeStyle(const Theme& theme, float ui_scale) {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 0.0f;
    style.ChildRounding = 4.0f * ui_scale;
    style.FrameRounding = 2.0f * ui_scale;
    style.PopupRounding = 4.0f * ui_scale;
    style.GrabRounding = 2.0f * ui_scale;
    style.ScrollbarRounding = 4.0f * ui_scale;
    style.WindowBorderSize = 0.0f;
    style.FrameBorderSize = 1.0f * ui_scale;
    style.PopupBorderSize = 1.0f * ui_scale;
    style.WindowPadding = ImVec2(0.0f, 0.0f);
    style.FramePadding = ImVec2(8.0f * ui_scale, 4.0f * ui_scale);
    style.ItemSpacing = ImVec2(8.0f * ui_scale, 8.0f * ui_scale);
    style.WindowTitleAlign = ImVec2(0.5f, 0.5f);
    style.FontSizeBase = 15.0f * ui_scale;

    const ThemeColors& c = theme.colors;
    ImVec4* colors = style.Colors;
    colors[ImGuiCol_Text] = ImGui::ColorConvertU32ToFloat4(c.text);
    colors[ImGuiCol_TextDisabled] = ImGui::ColorConvertU32ToFloat4(c.text_faint);
    colors[ImGuiCol_WindowBg] = ImGui::ColorConvertU32ToFloat4(c.background);
    colors[ImGuiCol_ChildBg] = ImGui::ColorConvertU32ToFloat4(c.surface);
    colors[ImGuiCol_PopupBg] = ImGui::ColorConvertU32ToFloat4(c.surface_raised);
    colors[ImGuiCol_Border] = ImGui::ColorConvertU32ToFloat4(c.border);
    colors[ImGuiCol_BorderShadow] = ImVec4(0, 0, 0, 0);
    colors[ImGuiCol_FrameBg] = ImGui::ColorConvertU32ToFloat4(c.surface);
    colors[ImGuiCol_FrameBgHovered] = ImGui::ColorConvertU32ToFloat4(c.surface_hover);
    colors[ImGuiCol_FrameBgActive] = ImGui::ColorConvertU32ToFloat4(c.surface_hover);
    colors[ImGuiCol_TitleBg] = ImGui::ColorConvertU32ToFloat4(c.surface);
    colors[ImGuiCol_TitleBgActive] = ImGui::ColorConvertU32ToFloat4(c.surface);
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
    colors[ImGuiCol_ScrollbarGrab] = ImGui::ColorConvertU32ToFloat4(c.border);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImGui::ColorConvertU32ToFloat4(c.border_hover);
    colors[ImGuiCol_ScrollbarGrabActive] = ImGui::ColorConvertU32ToFloat4(c.border_hover);
    colors[ImGuiCol_CheckMark] = ImGui::ColorConvertU32ToFloat4(c.accent);
    colors[ImGuiCol_SliderGrab] = ImGui::ColorConvertU32ToFloat4(c.border_hover);
    colors[ImGuiCol_SliderGrabActive] = ImGui::ColorConvertU32ToFloat4(c.accent);
    colors[ImGuiCol_Button] = ImGui::ColorConvertU32ToFloat4(c.surface_raised);
    colors[ImGuiCol_ButtonHovered] = ImGui::ColorConvertU32ToFloat4(c.surface_hover);
    colors[ImGuiCol_ButtonActive] = ImGui::ColorConvertU32ToFloat4(c.surface_hover);
    colors[ImGuiCol_Header] = ImGui::ColorConvertU32ToFloat4(c.surface_hover);
    colors[ImGuiCol_HeaderHovered] = ImGui::ColorConvertU32ToFloat4(c.surface_raised);
    colors[ImGuiCol_HeaderActive] = ImGui::ColorConvertU32ToFloat4(c.surface_raised);
    colors[ImGuiCol_Separator] = ImGui::ColorConvertU32ToFloat4(c.border);
    colors[ImGuiCol_ResizeGrip] = ImVec4(0, 0, 0, 0);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(0.05f, 1.0f, 0.18f, 0.28f);
    colors[ImGuiCol_NavHighlight] = ImGui::ColorConvertU32ToFloat4(c.accent);
    colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0, 0, 0, 0.6f);
}

void loadFonts(Fonts& fonts, const Theme& theme, float ui_scale) {
    ImGuiIO& io = ImGui::GetIO();
    ImFont* default_font = nullptr;

    auto ensureDefault = [&]() -> ImFont* {
        if (!default_font) {
            default_font = io.Fonts->AddFontDefault();
        }
        return default_font;
    };

    const float s = ui_scale;
    fonts.serif_display = addFont(theme.typography.serif_bold, 62.0f * s, nullptr);
    fonts.serif_big = addFont(theme.typography.serif, 32.0f * s, nullptr);
    fonts.serif_title = addFont(theme.typography.serif, 21.0f * s, nullptr);
    fonts.serif_body = addFont(theme.typography.serif, 15.0f * s, nullptr);
    fonts.serif_small = addFont(theme.typography.serif, 13.0f * s, nullptr);
    fonts.sans = addFont(theme.typography.sans, 15.0f * s, nullptr);
    fonts.sans_regular = addFont(theme.typography.sans_regular, 17.5f * s, nullptr);
    fonts.sans_small = addFont(theme.typography.sans, 12.5f * s, nullptr);
    fonts.sans_bold = addFont(theme.typography.sans_bold, 47.0f * s, nullptr);
    fonts.mono = addFont(theme.typography.mono, 13.0f * s, nullptr);

    ImFont* fallback = ensureDefault();
    if (!fonts.serif_big) fonts.serif_big = fallback;
    if (!fonts.serif_display) fonts.serif_display = fonts.serif_big;
    if (!fonts.serif_title) fonts.serif_title = fallback;
    if (!fonts.serif_body) fonts.serif_body = fallback;
    if (!fonts.serif_small) fonts.serif_small = fallback;
    if (!fonts.sans) fonts.sans = fallback;
    if (!fonts.sans_regular) fonts.sans_regular = fonts.sans;
    if (!fonts.sans_small) fonts.sans_small = fallback;
    if (!fonts.sans_bold) fonts.sans_bold = fonts.sans;
    if (!fonts.mono) fonts.mono = fallback;

    io.FontDefault = fonts.sans;
}
