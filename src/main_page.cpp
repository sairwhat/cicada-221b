#include "app.h"

#include <algorithm>
#include <cctype>
#include <cfloat>

#include "widgets.h"

namespace {

ImVec2 measureSized(ImFont* font, float size, const std::string& value) {
    if (!font || size <= 0.0f) {
        return ImVec2(0.0f, 0.0f);
    }
    return font->CalcTextSizeA(size, FLT_MAX, 0.0f, value.c_str());
}

void textSized(ImDrawList* draw_list, ImFont* font, float size, ImVec2 position, ImU32 color,
               const std::string& value) {
    if (font && size > 0.0f) {
        draw_list->AddText(font, size, position, color, value.c_str());
    }
}

void textCenteredSized(ImDrawList* draw_list, ImFont* font, float size, float center_x, float top,
                       ImU32 color, const std::string& value) {
    const ImVec2 bounds = measureSized(font, size, value);
    textSized(draw_list, font, size, ImVec2(center_x - bounds.x * 0.5f, top), color, value);
}

// "Sherlock Holmes" -> "Sherlock"; falls back to the username.
std::string greetingName(const auth::User& user) {
    std::string name = auth::trim(user.full_name);
    if (name.empty()) {
        name = user.username;
    }
    const std::size_t space = name.find(' ');
    if (space != std::string::npos) {
        name = name.substr(0, space);
    }
    if (name.empty()) {
        return "detective";
    }
    name[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])));
    return name;
}

struct CardSpec {
    const char* label;
    const char* section;
    const Texture* art;
    float art_scale;      // drawn width relative to the card width
    bool bottom_anchored; // pinned to the bottom edge instead of centred
    float offset_x;       // horizontal nudge, fraction of the card width
    float offset_y;       // vertical nudge, fraction of the card height
};

} // namespace

void App::drawMain() {
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    const float width = display.x;
    const float height = display.y;
    const float s = ui_scale_;
    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    draw_list->AddRectFilled(ImVec2(0, 0), display, theme_.colors.background);

    // ---- Header -------------------------------------------------------------
    const float menu_x = width * 0.0195f;
    const float menu_y = height * 0.0493f;
    const float menu_w = width * 0.0207f;
    const float menu_h = height * 0.0250f;

    const ImVec2 menu_hit_min(menu_x - 9.0f * s, menu_y - 10.0f * s);
    const ImVec2 menu_hit_size(menu_w + 18.0f * s, menu_h + 20.0f * s);
    ImGui::SetCursorScreenPos(menu_hit_min);
    const bool menu_clicked = ImGui::InvisibleButton("##main_menu_button", menu_hit_size);
    const bool menu_hovered = ImGui::IsItemHovered();
    if (menu_hovered) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        draw_list->AddRectFilled(menu_hit_min, menu_hit_min + menu_hit_size,
                                 theme_.colors.surface_hover, 3.0f * s);
    }

    const float line_thickness = std::max(1.5f, 2.2f * s);
    const float line_gap = (menu_h - 3.0f * line_thickness) * 0.5f;
    for (int i = 0; i < 3; ++i) {
        const float y = menu_y + static_cast<float>(i) * (line_thickness + line_gap);
        draw_list->AddLine(ImVec2(menu_x, y), ImVec2(menu_x + menu_w, y),
                           theme_.colors.text, line_thickness);
    }

    const float logo_h = height * 0.0435f;
    const float logo_w = logo_h * (485.0f / 186.0f);
    const float logo_x = width * 0.0695f;
    const float logo_y = height * 0.0410f;
    if (logo_.valid()) {
        draw_list->AddImage(logo_.id(), ImVec2(logo_x, logo_y),
                            ImVec2(logo_x + logo_w, logo_y + logo_h), ImVec2(0, 0), ImVec2(1, 1),
                            IM_COL32(222, 222, 222, 240));
    }

    const float brand_size = height * 0.0350f;
    textSized(draw_list, fonts_.serif_title, brand_size,
              ImVec2(width * 0.1375f, logo_y + logo_h * 0.5f - brand_size * 0.547f - 5.0f * s),
              theme_.colors.text, "Cicada 221B");

    // ---- Greeting -----------------------------------------------------------
    const std::string greeting = "Hello, " + greetingName(current_user_) + "!";
    const float title_size = height * 0.0935f;
    textCenteredSized(draw_list, fonts_.serif_display, title_size, width * 0.5f,
                      height * 0.1310f, theme_.colors.text, greeting);

    // ---- Section cards ------------------------------------------------------
    const CardSpec cards[4] = {
        {"POST", "POST", &art_post_, 1.72f, false, 0.0f, -0.010f},
        {"SEARCH", "SEARCH", &art_search_, 0.95f, false, 0.012f, 0.054f},
        {"ABOUT US", "ABOUT US", &art_about_, 1.00f, true, 0.0f, 0.0f},
        {"LATEST", "LATEST", &art_latest_, 0.95f, false, -0.022f, 0.034f},
    };

    const float cards_left = width * 0.0271f;
    const float card_width = width * 0.2176f;
    const float gap = width * 0.0290f;
    const float card_height = height * 0.689f;
    const float cards_top = height * 0.2645f;
    const float border_thickness = std::max(1.0f, 1.15f * s);
    const float label_size = card_width * 0.194f;

    for (int i = 0; i < 4; ++i) {
        const CardSpec& card = cards[i];
        const ImVec2 min(cards_left + static_cast<float>(i) * (card_width + gap), cards_top);
        const ImVec2 max(min.x + card_width, min.y + card_height);

        ImGui::PushID(card.label);
        ImGui::SetCursorScreenPos(min);
        const bool pressed = ImGui::InvisibleButton("##card", ImVec2(card_width, card_height));
        const bool hovered = ImGui::IsItemHovered();
        ImGui::PopID();
        if (hovered) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        }

        draw_list->AddRectFilled(min, max, theme_.colors.background);

        if (card.art && card.art->valid()) {
            const float image_w = static_cast<float>(card.art->width);
            const float image_h = static_cast<float>(card.art->height);
            draw_list->PushClipRect(min + ImVec2(1.0f, 1.0f), max - ImVec2(1.0f, 1.0f), true);
            if (card.bottom_anchored) {
                const float draw_w = card_width * card.art_scale;
                const float draw_h = draw_w * image_h / image_w;
                const ImVec2 art_min((min.x + max.x - draw_w) * 0.5f, max.y - draw_h);
                draw_list->AddImage(card.art->id(), art_min,
                                    art_min + ImVec2(draw_w, draw_h));
            } else {
                const float draw_w = card_width * card.art_scale;
                const float draw_h = draw_w * image_h / image_w;
                const ImVec2 art_min((min.x + max.x - draw_w) * 0.5f + card.offset_x * card_width,
                                     (min.y + max.y - draw_h) * 0.5f +
                                         card.offset_y * card_height);
                draw_list->AddImage(card.art->id(), art_min,
                                    art_min + ImVec2(draw_w, draw_h));
            }
            draw_list->PopClipRect();
        }

        draw_list->AddRect(min, max,
                           hovered ? theme_.colors.card_border_hover : theme_.colors.card_border,
                           0.0f, 0, border_thickness);

        const ImVec2 label_bounds = measureSized(fonts_.sans_bold, label_size, card.label);
        textSized(draw_list, fonts_.sans_bold, label_size,
                  ImVec2((min.x + max.x - label_bounds.x) * 0.5f,
                         (min.y + max.y) * 0.5f - label_size * 0.547f),
                  IM_COL32(255, 255, 255, 255), card.label);

        if (pressed && main_guard_frames_ <= 0) {
            if (card.section == std::string("POST")) {
                openPost();
            } else if (card.section == std::string("SEARCH")) {
                openSearch();
            } else if (card.section == std::string("ABOUT US")) {
                page_ = Page::About;
            } else if (card.section == std::string("LATEST")) {
                page_ = Page::Latest;
            }
        }
    }

    // ---- Account menu -------------------------------------------------------
    if (menu_clicked && main_guard_frames_ <= 0) {
        ImGui::OpenPopup("##main_menu");
    }

    ImGui::SetNextWindowPos(ImVec2(menu_x - 12.0f * s, menu_y + menu_h + 14.0f * s));
    ImGui::SetNextWindowSize(ImVec2(268.0f * s, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f * s, 14.0f * s));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10.0f * s, 8.0f * s));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 6.0f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f * s, 6.0f * s));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, theme_.colors.surface_raised);
    ImGui::PushStyleColor(ImGuiCol_Border, theme_.colors.card_border);
    ImGui::PushStyleColor(ImGuiCol_Text, theme_.colors.text);
    ImGui::PushStyleColor(ImGuiCol_Header, IM_COL32(52, 52, 52, 255));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, IM_COL32(66, 66, 66, 255));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, IM_COL32(74, 74, 74, 255));
    ImGui::PushStyleColor(ImGuiCol_Separator, IM_COL32(90, 90, 90, 160));

    bool sign_out = false;
    if (ImGui::BeginPopup("##main_menu")) {
        ImDrawList* menu_draw_list = ImGui::GetWindowDrawList();
        const ImVec2 block = ImGui::GetCursorScreenPos();
        const float avatar_size = 34.0f * s;
        ui::avatar(menu_draw_list, block, block + ImVec2(avatar_size, avatar_size), user_avatar_,
                   theme_, s);

        const std::string name = current_user_.full_name.empty() ? current_user_.username
                                                                : current_user_.full_name;
        textSized(menu_draw_list, fonts_.serif_body, 16.0f * s,
                  ImVec2(block.x + avatar_size + 12.0f * s, block.y + 1.0f * s),
                  theme_.colors.text, name);
        textSized(menu_draw_list, fonts_.sans_small, 11.5f * s,
                  ImVec2(block.x + avatar_size + 12.0f * s, block.y + 21.0f * s),
                  theme_.colors.text_muted, "@" + current_user_.username);
        ImGui::Dummy(ImVec2(0.0f, avatar_size + 2.0f * s));

        if (current_user_.is_official && !current_user_.badge_number.empty()) {
            textSized(menu_draw_list, fonts_.sans_small, 11.0f * s,
                      ImGui::GetCursorScreenPos(), theme_.colors.text_faint,
                      "Official · Badge " + current_user_.badge_number);
            ImGui::Dummy(ImVec2(0.0f, 16.0f * s));
        }

        ImGui::Separator();
        if (ImGui::Selectable("Sign out")) {
            sign_out = true;
        }
        ImGui::EndPopup();
    }

    ImGui::PopStyleColor(7);
    ImGui::PopStyleVar(5);

    if (sign_out) {
        releaseTexture(user_avatar_);
        current_user_ = auth::User{};
        resetPostDraft();
        search_ = {};
        selected_case_.clear();
        page_ = Page::Login;
        login_.password.clear();
        login_.error.clear();
        showToast("Signed out.", true);
    }

    if (main_guard_frames_ > 0) {
        --main_guard_frames_;
    }
}
