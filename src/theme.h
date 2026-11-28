#pragma once

#include <string>

#include "imgui.h"

struct AppWindowConfig {
    std::string title = "Cicada 221B";
    int design_width = 1280;
    int design_height = 720;
    int min_width = 1100;
    int min_height = 640;
};

struct ThemeColors {
    ImU32 background = IM_COL32(0, 0, 0, 255);
    ImU32 surface = IM_COL32(9, 9, 9, 255);
    ImU32 surface_hover = IM_COL32(19, 19, 19, 255);
    ImU32 surface_raised = IM_COL32(22, 22, 22, 255);
    ImU32 border = IM_COL32(189, 189, 189, 140);
    ImU32 border_hover = IM_COL32(230, 230, 230, 242);
    ImU32 text = IM_COL32(246, 246, 246, 255);
    ImU32 text_muted = IM_COL32(168, 168, 168, 255);
    ImU32 text_faint = IM_COL32(110, 110, 110, 255);
    ImU32 accent = IM_COL32(31, 255, 66, 255);
    ImU32 button = IM_COL32(222, 222, 222, 255);
    ImU32 button_hover = IM_COL32(255, 255, 255, 255);
    ImU32 button_text = IM_COL32(10, 10, 10, 255);
    ImU32 error = IM_COL32(255, 87, 87, 255);
    ImU32 success = IM_COL32(87, 230, 117, 255);
    ImU32 card_border = IM_COL32(212, 209, 209, 255);
    ImU32 card_border_hover = IM_COL32(255, 255, 255, 255);
};

struct GlobeConfig {
    int meridians = 24;
    int parallels = 11;
    int segments = 64;
    float speed = 0.16f;
    float thickness = 1.35f;
    float glow = 0.16f;
    ImVec4 color = ImVec4(0.05f, 1.0f, 0.18f, 1.0f);
};

struct TypographyConfig {
    std::string serif = "C:/Windows/Fonts/georgia.ttf";
    std::string serif_bold = "C:/Windows/Fonts/timesbd.ttf";
    std::string sans = "C:/Windows/Fonts/segoeui.ttf";
    std::string sans_regular = "C:/Windows/Fonts/arial.ttf";
    std::string sans_bold = "C:/Windows/Fonts/arialbd.ttf";
    std::string mono = "C:/Windows/Fonts/consola.ttf";
};

struct Theme {
    AppWindowConfig app;
    ThemeColors colors;
    GlobeConfig globe;
    TypographyConfig typography;
};

struct Fonts {
    ImFont* serif_display = nullptr; // main panel greeting
    ImFont* serif_big = nullptr;     // page title
    ImFont* serif_title = nullptr;   // dialog wordmark
    ImFont* serif_body = nullptr;    // labels, buttons, links
    ImFont* serif_small = nullptr;   // field labels
    ImFont* sans = nullptr;          // input text
    ImFont* sans_regular = nullptr;  // post page body (Arial)
    ImFont* sans_small = nullptr;    // helper text
    ImFont* sans_bold = nullptr;     // main panel card labels
    ImFont* mono = nullptr;          // code / technical text
};

// Loads config/ui.json. Missing or invalid values keep the defaults.
Theme loadTheme(const std::string& path);

// Applies theme colors to the global ImGui style.
void applyThemeStyle(const Theme& theme, float ui_scale);

// Loads the app fonts at physical pixel sizes.
void loadFonts(Fonts& fonts, const Theme& theme, float ui_scale);
