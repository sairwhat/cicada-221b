#include "app.h"

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <sstream>
#include <string>
#include <vector>

#include "widgets.h"
#include "imgui_stdlib.h"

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

std::vector<std::string> wrapText(ImFont* font, float size, const std::string& value,
                                  float max_width, std::size_t max_lines = 0) {
    std::vector<std::string> lines;
    std::istringstream stream(value);
    std::string word;
    std::string line;
    while (stream >> word) {
        const std::string candidate = line.empty() ? word : line + " " + word;
        if (line.empty() || measureSized(font, size, candidate).x <= max_width) {
            line = candidate;
        } else {
            lines.push_back(line);
            line = word;
        }
    }
    if (!line.empty()) {
        lines.push_back(line);
    }
    if (max_lines > 0 && lines.size() > max_lines) {
        lines.resize(max_lines);
        lines.back() += "...";
    }
    return lines;
}

std::string truncateToWidth(ImFont* font, float size, const std::string& value, float max_width) {
    if (measureSized(font, size, value).x <= max_width) {
        return value;
    }
    std::string result = value;
    while (!result.empty() && measureSized(font, size, result + "...").x > max_width) {
        result.pop_back();
    }
    return result.empty() ? std::string{} : result + "...";
}

int ageFromDate(const std::string& date_of_birth) {
    int year = 0;
    int month = 0;
    int day = 0;
    if (std::sscanf(date_of_birth.c_str(), "%d-%d-%d", &year, &month, &day) != 3) {
        return -1;
    }
    if (year < 1900 || month < 1 || month > 12 || day < 1 || day > 31) {
        return -1;
    }

    const std::time_t now = std::time(nullptr);
    std::tm local{};
    if (const std::tm* today = std::localtime(&now)) {
        local = *today;
    }
    const int current_year = local.tm_year + 1900;
    const int current_month = local.tm_mon + 1;
    const int current_day = local.tm_mday;
    int age = current_year - year;
    if (current_month < month || (current_month == month && current_day < day)) {
        --age;
    }
    return age >= 0 ? age : -1;
}

std::string uploadCount(std::size_t count) {
    return std::to_string(count) + (count == 1 ? " file" : " files");
}

} // namespace

void App::drawPost() {
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    const float width = display.x;
    const float height = display.y;
    const float s = ui_scale_;
    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    const ImU32 field_fill = IM_COL32(217, 217, 217, 255);
    const ImU32 field_fill_hover = IM_COL32(228, 228, 228, 255);
    const ImU32 dark_ink = IM_COL32(27, 27, 27, 255);
    const ImU32 dark_muted = IM_COL32(109, 109, 109, 255);
    const ImU32 heading_text = IM_COL32(216, 216, 216, 255);
    const ImU32 body_text = IM_COL32(211, 211, 211, 255);
    const ImU32 faint_text = IM_COL32(111, 111, 111, 255);

    const float body_size = height * 0.0222f;
    const float small_size = height * 0.0180f;
    const float anonymous_size = height * 0.0201f;
    ImFont* body_font = fonts_.sans_regular ? fonts_.sans_regular : fonts_.sans;

    draw_list->AddRectFilled(ImVec2(0, 0), display, theme_.colors.background);

    // ---- Header -------------------------------------------------------------
    const float menu_x = width * 0.0203f;
    const float menu_y = height * 0.0397f;
    const float menu_w = width * 0.0185f;
    const float menu_h = height * 0.0168f;

    ImGui::SetCursorScreenPos(ImVec2(menu_x - 8.0f * s, menu_y - 8.0f * s));
    const bool menu_clicked =
        ImGui::InvisibleButton("##post_menu", ImVec2(menu_w + 16.0f * s, menu_h + 16.0f * s));
    const bool menu_hovered = ImGui::IsItemHovered();
    if (menu_hovered) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        draw_list->AddRectFilled(ImVec2(menu_x - 8.0f * s, menu_y - 8.0f * s),
                                 ImVec2(menu_x + menu_w + 8.0f * s, menu_y + menu_h + 8.0f * s),
                                 theme_.colors.surface_hover, 3.0f * s);
    }

    const float line_thickness = std::max(1.5f, 1.8f * s);
    const float line_gap = (menu_h - 3.0f * line_thickness) * 0.5f;
    for (int i = 0; i < 3; ++i) {
        const float y = menu_y + static_cast<float>(i) * (line_thickness + line_gap);
        draw_list->AddLine(ImVec2(menu_x, y), ImVec2(menu_x + menu_w, y), theme_.colors.text,
                           line_thickness);
    }

    const float logo_x = width * 0.0398f;
    const float logo_h = height * 0.0435f;
    const float logo_w = width * 0.0860f;
    const float logo_y = height * 0.0330f;
    const float brand_size = height * 0.0350f;
    const float brand_x = width * 0.1415f;
    const float brand_y = height * 0.0313f;

    bool go_home = false;
    const ImVec2 home_min(logo_x - 5.0f * s, logo_y - 5.0f * s);
    const ImVec2 home_size(brand_x - logo_x + width * 0.115f + 10.0f * s, logo_h + 10.0f * s);
    ImGui::SetCursorScreenPos(home_min);
    const bool home_clicked = ImGui::InvisibleButton("##post_home", home_size);
    if (ImGui::IsItemHovered()) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    if (home_clicked && post_guard_frames_ <= 0) {
        go_home = true;
    }

    if (logo_.valid()) {
        draw_list->AddImage(logo_.id(), ImVec2(logo_x, logo_y), ImVec2(logo_x + logo_w, logo_y + logo_h),
                            ImVec2(0, 0), ImVec2(1, 1), IM_COL32(222, 222, 222, 240));
    }
    textSized(draw_list, fonts_.serif_title, brand_size, ImVec2(brand_x, brand_y),
              theme_.colors.text, "Cicada 221B");

    const ImVec2 upload_min(width * 0.8172f, height * 0.0611f);
    const ImVec2 upload_size(width * 0.1625f, height * 0.0264f);
    ImGui::SetCursorScreenPos(upload_min);
    const bool upload_clicked = ImGui::InvisibleButton("##post_upload", upload_size);
    const bool upload_hovered = ImGui::IsItemHovered();
    const bool upload_held = ImGui::IsItemActive();
    if (upload_hovered) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    draw_list->AddRectFilled(upload_min, upload_min + upload_size,
                             upload_held ? IM_COL32(238, 238, 238, 255)
                                         : (upload_hovered ? IM_COL32(255, 255, 255, 255)
                                                           : field_fill),
                             1.0f * s);
    draw_list->AddRect(upload_min, upload_min + upload_size, IM_COL32(163, 163, 163, 255),
                       1.0f * s, 0, 1.0f * s);
    const float upload_font = height * 0.0215f;
    const ImVec2 upload_label = measureSized(body_font, upload_font, "Upload");
    textSized(draw_list, body_font, upload_font,
              ImVec2(upload_min.x + (upload_size.x - upload_label.x) * 0.5f,
                     upload_min.y + (upload_size.y - upload_label.y) * 0.5f),
              IM_COL32(18, 18, 18, 255), "Upload");

    if (upload_clicked && post_guard_frames_ <= 0) {
        submitPost();
    }

    // ---- Profile column -----------------------------------------------------
    const float avatar_x = width * 0.0833f;
    const float avatar_y = height * 0.1603f;
    const float avatar_size = height * 0.2039f;
    const ImVec2 avatar_min(avatar_x, avatar_y);
    const ImVec2 avatar_max(avatar_x + avatar_size, avatar_y + avatar_size);

    draw_list->AddRectFilled(avatar_min, avatar_max, IM_COL32(2, 2, 4, 255));
    if (user_avatar_.valid()) {
        draw_list->PushClipRect(avatar_min, avatar_max, true);
        const float image_w = static_cast<float>(user_avatar_.width);
        const float image_h = static_cast<float>(user_avatar_.height);
        const float factor = std::max(avatar_size / image_w, avatar_size / image_h);
        const ImVec2 art_size(image_w * factor, image_h * factor);
        const ImVec2 art_min(avatar_min.x + (avatar_size - art_size.x) * 0.5f,
                             avatar_min.y + (avatar_size - art_size.y) * 0.5f);
        draw_list->AddImage(user_avatar_.id(), art_min, art_min + art_size);
        draw_list->PopClipRect();
    } else {
        // Placeholder portrait, matching the design's light-grey silhouette.
        const float center_x = (avatar_min.x + avatar_max.x) * 0.5f;
        draw_list->AddCircleFilled(ImVec2(center_x, avatar_min.y + avatar_size * 0.345f),
                                   avatar_size * 0.205f, IM_COL32(84, 84, 84, 255), 48);
        const ImVec2 shoulders_min(avatar_min.x + avatar_size * 0.075f,
                                   avatar_min.y + avatar_size * 0.595f);
        const ImVec2 shoulders_max(avatar_min.x + avatar_size * 0.925f, avatar_max.y);
        draw_list->AddRectFilled(shoulders_min, shoulders_max, IM_COL32(84, 84, 84, 255),
                                 avatar_size * 0.19f, ImDrawFlags_RoundCornersTop);
    }
    draw_list->AddRect(avatar_min, avatar_max, IM_COL32(137, 137, 137, 255), 0.0f, 0,
                       1.15f * s);

    const std::string verified =
        current_user_.is_official ? "Verified Account" : "Member";
    textCenteredSized(draw_list, body_font, small_size, (avatar_min.x + avatar_max.x) * 0.5f,
                      avatar_max.y + height * 0.0100f, faint_text, verified);

    const float info_x = width * 0.0629f;
    const float info_width = width * 0.1670f;
    const float info_line = height * 0.0295f;
    float info_y = height * 0.4130f;

    std::string display_name = current_user_.full_name.empty() ? current_user_.username
                                                               : current_user_.full_name;
    const std::vector<std::string> name_lines =
        wrapText(body_font, body_size, display_name, info_width, 2);
    for (const std::string& line : name_lines) {
        textSized(draw_list, body_font, body_size, ImVec2(info_x, info_y), body_text, line);
        info_y += info_line;
    }

    if (!current_user_.email.empty()) {
        textSized(draw_list, body_font, body_size, ImVec2(info_x, info_y), body_text,
                  truncateToWidth(body_font, body_size, current_user_.email, info_width));
        info_y += info_line;
    }

    const int age = ageFromDate(current_user_.date_of_birth);
    if (age >= 0) {
        textSized(draw_list, body_font, body_size, ImVec2(info_x, info_y), body_text,
                  std::to_string(age) + " years old");
        info_y += info_line;
    }

    textSized(draw_list, body_font, body_size, ImVec2(info_x, height * 0.5700f), heading_text,
              "Contributions");

    const ImVec2 contributions_min(info_x, height * 0.5972f);
    const ImVec2 contributions_size(width * 0.1674f, height * 0.1361f);
    draw_list->AddRectFilled(contributions_min, contributions_min + contributions_size,
                             IM_COL32(216, 216, 216, 255));
    const int contribution_count = posts_.countFor(current_user_.username);
    const std::string contribution_copy =
        "You have " + std::to_string(contribution_count) +
        (contribution_count == 1 ? " contribution" : " contributions") + " as of now";
    const float contribution_font = height * 0.0201f;
    float contribution_y = contributions_min.y + 23.0f * s;
    for (const std::string& line :
         wrapText(body_font, contribution_font, contribution_copy,
                  contributions_size.x - 94.0f * s)) {
        textSized(draw_list, body_font, contribution_font,
                  ImVec2(contributions_min.x + 28.0f * s, contribution_y),
                  IM_COL32(107, 107, 107, 255), line);
        contribution_y += height * 0.0260f;
    }

    // ---- Compose column -----------------------------------------------------
    const float compose_x = width * 0.3423f;
    const float compose_w = width * 0.5188f;

    textSized(draw_list, body_font, body_size, ImVec2(compose_x, height * 0.1322f),
              heading_text, "Provide a Description:");

    const ImVec2 field_min(compose_x, height * 0.1736f);
    const ImVec2 field_size(compose_w, height * 0.4528f);

    ImGui::PushID("##post_description");
    ImGui::PushFont(body_font, body_size);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(18.0f * s, 26.0f * s));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 9.0f * s);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, field_fill);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, field_fill_hover);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, field_fill_hover);
    ImGui::PushStyleColor(ImGuiCol_Text, dark_ink);
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, dark_muted);
    ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, IM_COL32(37, 36, 36, 255));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, IM_COL32(55, 55, 56, 255));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, IM_COL32(78, 78, 78, 255));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive, IM_COL32(92, 92, 92, 255));
    ImGui::PushStyleColor(ImGuiCol_TextSelectedBg, IM_COL32(55, 55, 55, 90));

    ImGui::SetCursorScreenPos(field_min);
    const bool description_edited =
        ImGui::InputTextMultiline("##description", &post_.description, field_size,
                                  ImGuiInputTextFlags_AllowTabInput |
                                      ImGuiInputTextFlags_WordWrap);
    const ImVec2 field_draw_min = ImGui::GetItemRectMin();
    const ImVec2 field_draw_max = ImGui::GetItemRectMax();
    const bool description_active = ImGui::IsItemActive();

    if (post_.description.empty() && !description_active) {
        textSized(draw_list, body_font, body_size,
                  ImVec2(field_draw_min.x + 18.0f * s, field_draw_min.y + 26.0f * s),
                  dark_muted, "Spill the tea missy?");
    }
    if (post_.description.empty()) {
        // The reference design shows a slim scrollbar even in the empty state.
        const float track_w = 9.0f * s;
        const ImVec2 track_min(field_draw_max.x - 12.0f * s, field_draw_min.y + 7.0f * s);
        const ImVec2 track_max(track_min.x + track_w, field_draw_max.y - 7.0f * s);
        draw_list->AddRectFilled(track_min, track_max, IM_COL32(37, 36, 36, 255),
                                 track_w * 0.5f);
        const ImVec2 thumb_min(track_min.x + 2.0f * s, track_min.y + 1.5f * s);
        const ImVec2 thumb_max(track_max.x - 2.0f * s, track_max.y - 1.5f * s);
        draw_list->AddRectFilled(thumb_min, thumb_max, IM_COL32(56, 56, 57, 255),
                                 (thumb_max.x - thumb_min.x) * 0.5f);
    }
    if (!post_.error.empty()) {
        draw_list->AddRect(field_draw_min, field_draw_max, theme_.colors.error, 0.0f, 0,
                           1.5f * s);
    }

    ImGui::PopStyleColor(10);
    ImGui::PopStyleVar(4);
    ImGui::PopFont();
    ImGui::PopID();
    if (description_edited && !post_.error.empty()) {
        post_.error.clear();
    }

    // Tags -------------------------------------------------------------------
    textSized(draw_list, body_font, body_size, ImVec2(compose_x, height * 0.6396f),
              heading_text, "Add tags:");

    const ImVec2 tag_min(width * 0.4116f, height * 0.6351f);
    const ImVec2 tag_size(width * 0.0789f, height * 0.0393f);
    ImGui::SetCursorScreenPos(tag_min);
    ImGui::PushID("##post_tag_input");
    ImGui::PushFont(body_font, body_size);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(8.0f * s, (tag_size.y - body_size) * 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 1.0f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f * s);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, field_fill);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, field_fill_hover);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, field_fill_hover);
    ImGui::PushStyleColor(ImGuiCol_Text, dark_ink);
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, dark_muted);
    ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(150, 150, 150, 190));
    ImGui::SetNextItemWidth(tag_size.x);
    const bool tag_entered =
        ImGui::InputText("##tag", &post_.tag_input, ImGuiInputTextFlags_EnterReturnsTrue);
    const bool tag_changed = ImGui::IsItemEdited();
    ImGui::PopStyleColor(6);
    ImGui::PopStyleVar(3);
    ImGui::PopFont();
    ImGui::PopID();

    if (tag_entered) {
        addPostTag(post_.tag_input);
        post_.tag_input.clear();
    } else if (tag_changed) {
        std::size_t comma = post_.tag_input.find(',');
        while (comma != std::string::npos) {
            addPostTag(post_.tag_input.substr(0, comma));
            post_.tag_input.erase(0, comma + 1);
            comma = post_.tag_input.find(',');
        }
    }

    const float chips_left = width * 0.3584f;
    const float chips_width = width * 0.1813f;
    const float chip_height = height * 0.0280f;
    const float chip_font = height * 0.0194f;
    const float chip_gap = 6.0f * s;
    float chip_x = chips_left;
    float chip_y = height * 0.6908f;
    int remove_tag = -1;

    for (int i = 0; i < static_cast<int>(post_.tags.size()); ++i) {
        const std::string& tag = post_.tags[static_cast<std::size_t>(i)];
        const ImVec2 label_size = measureSized(body_font, chip_font, tag);
        const float chip_w = 20.0f * s + label_size.x + 9.0f * s;
        if (chip_x > chips_left && chip_x + chip_w > chips_left + chips_width) {
            chip_x = chips_left;
            chip_y += chip_height + 4.0f * s;
        }
        const ImVec2 chip_min(chip_x, chip_y);
        const ImVec2 chip_max(chip_x + chip_w, chip_y + chip_height);

        ImGui::PushID(i);
        ImGui::SetCursorScreenPos(chip_min);
        const bool clicked = ImGui::InvisibleButton("##tag_chip", ImVec2(chip_w, chip_height));
        const bool hovered = ImGui::IsItemHovered();
        ImGui::PopID();
        if (hovered) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        }

        draw_list->AddRectFilled(chip_min, chip_max,
                                 hovered ? IM_COL32(238, 238, 238, 255) : field_fill,
                                 1.0f * s);
        draw_list->AddRect(chip_min, chip_max, IM_COL32(178, 178, 178, 150), 1.0f * s, 0,
                           1.0f * s);
        textSized(draw_list, body_font, chip_font * 0.92f,
                  ImVec2(chip_min.x + 7.0f * s,
                         chip_min.y + (chip_height - chip_font * 0.92f) * 0.5f - 1.0f * s),
                  IM_COL32(83, 83, 83, 255), "\xC3\x97");
        textSized(draw_list, body_font, chip_font,
                  ImVec2(chip_min.x + 20.0f * s,
                         chip_min.y + (chip_height - chip_font) * 0.5f - 1.0f * s),
                  IM_COL32(36, 36, 36, 255), tag);

        if (clicked) {
            remove_tag = i;
        }
        chip_x += chip_w + chip_gap;
    }

    if (remove_tag >= 0) {
        post_.tags.erase(post_.tags.begin() + remove_tag);
    }
    const float chips_bottom = chip_y + chip_height;

    // Preview link -----------------------------------------------------------
    const float preview_y = std::max(height * 0.7900f, chips_bottom + 10.0f * s);
    draw_list->AddCircleFilled(ImVec2(compose_x + 2.0f * s, preview_y + 8.0f * s), 1.4f * s,
                               IM_COL32(92, 92, 92, 255));
    if (ui::link("##post_preview", fonts_.sans_small, "Preview",
                 ImVec2(compose_x + 10.0f * s, preview_y), IM_COL32(104, 104, 104, 255),
                 IM_COL32(198, 198, 198, 255))) {
        ImGui::OpenPopup("##post_preview");
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20.0f * s, 18.0f * s));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 6.0f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_PopupBg, theme_.colors.surface_raised);
    ImGui::PushStyleColor(ImGuiCol_Border, theme_.colors.card_border);
    ImGui::SetNextWindowSize(ImVec2(width * 0.42f, 0.0f));
    if (ImGui::BeginPopup("##post_preview")) {
        ImGui::PushFont(fonts_.serif_big, height * 0.0330f);
        ImGui::TextUnformatted("Post preview");
        ImGui::PopFont();
        ImGui::Spacing();
        ImGui::TextDisabled("%s", post_.anonymous ? "Anonymous" : current_user_.full_name.c_str());
        ImGui::Spacing();
        ImGui::PushTextWrapPos(width * 0.39f);
        if (post_.description.empty()) {
            ImGui::TextDisabled("Nothing written yet.");
        } else {
            ImGui::TextUnformatted(post_.description.c_str());
        }
        ImGui::PopTextWrapPos();
        if (!post_.tags.empty()) {
            ImGui::Spacing();
            std::string tag_line;
            for (const std::string& tag : post_.tags) {
                if (!tag_line.empty()) {
                    tag_line += "  ";
                }
                tag_line += "#" + tag;
            }
            ImGui::TextDisabled("%s", tag_line.c_str());
        }
        if (!post_.attachments.empty()) {
            ImGui::Spacing();
            ImGui::TextDisabled("%s attached", uploadCount(post_.attachments.size()).c_str());
        }
        ImGui::Spacing();
        if (ImGui::Button("Close")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(3);

    // Attachments and submit row --------------------------------------------
    const float select_y = preview_y + height * 0.0417f;
    const ImVec2 select_min(compose_x, select_y);
    const ImVec2 select_size(width * 0.1774f, height * 0.0397f);
    ImGui::SetCursorScreenPos(select_min);
    const bool select_clicked = ImGui::InvisibleButton("##post_select", select_size);
    const bool select_hovered = ImGui::IsItemHovered();
    const bool select_held = ImGui::IsItemActive();
    if (select_hovered) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    draw_list->AddRectFilled(select_min, select_min + select_size,
                             select_held ? IM_COL32(238, 238, 238, 255)
                                         : (select_hovered ? IM_COL32(255, 255, 255, 255)
                                                           : field_fill),
                             1.0f * s);
    draw_list->AddRect(select_min, select_min + select_size, IM_COL32(158, 158, 158, 255),
                       1.0f * s, 0, 1.0f * s);
    const ImVec2 select_label = measureSized(body_font, body_size, "Select File");
    textSized(draw_list, body_font, body_size,
              ImVec2(select_min.x + (select_size.x - select_label.x) * 0.5f,
                     select_min.y + (select_size.y - select_label.y) * 0.5f),
              IM_COL32(18, 18, 18, 255), "Select File");

    const std::string file_hint = post_.attachments.empty()
                                      ? std::string("Up to 8 files (pdf, doc, txt, images)")
                                      : uploadCount(post_.attachments.size()) + " attached";
    textSized(draw_list, body_font, body_size,
              ImVec2(width * 0.5319f, select_min.y + (select_size.y - body_size) * 0.5f - 2.0f * s),
              heading_text, file_hint);

    if (select_clicked && post_guard_frames_ <= 0) {
        attachPostFiles();
    }

    float attachments_bottom = select_min.y + select_size.y;
    if (!post_.attachments.empty()) {
        const float file_gap = 8.0f * s;
        const float file_width = (compose_w - file_gap * 3.0f) * 0.25f;
        const float file_height = height * 0.0306f;
        const float file_font = height * 0.0180f;
        float file_x = compose_x;
        float file_y = select_min.y + select_size.y + 10.0f * s;
        int remove_file = -1;

        for (int i = 0; i < static_cast<int>(post_.attachments.size()); ++i) {
            if (i > 0 && i % 4 == 0) {
                file_x = compose_x;
                file_y += file_height + 5.0f * s;
            }
            const std::string& source = post_.attachments[static_cast<std::size_t>(i)];
            const std::string label = truncateToWidth(
                body_font, file_font, posts::displayName(source), file_width - 30.0f * s);
            const ImVec2 file_min(file_x, file_y);
            const ImVec2 file_max(file_x + file_width, file_y + file_height);

            ImGui::PushID(1000 + i);
            ImGui::SetCursorScreenPos(file_min);
            const bool clicked =
                ImGui::InvisibleButton("##attachment", ImVec2(file_width, file_height));
            const bool hovered = ImGui::IsItemHovered();
            ImGui::PopID();
            if (hovered) {
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            }

            draw_list->AddRectFilled(file_min, file_max, IM_COL32(20, 20, 22, 255), 2.0f * s);
            draw_list->AddRect(file_min, file_max,
                               hovered ? theme_.colors.border_hover : IM_COL32(112, 112, 112, 255),
                               2.0f * s, 0, 1.0f * s);
            textSized(draw_list, body_font, file_font,
                      ImVec2(file_min.x + 8.0f * s,
                             file_min.y + (file_height - file_font) * 0.5f - 1.0f * s),
                      IM_COL32(208, 208, 208, 255), label);
            textSized(draw_list, body_font, file_font * 0.92f,
                      ImVec2(file_max.x - 14.0f * s,
                             file_min.y + (file_height - file_font * 0.92f) * 0.5f - 1.0f * s),
                      IM_COL32(150, 150, 150, 255), "\xC3\x97");

            if (clicked) {
                remove_file = i;
            }
            file_x += file_width + file_gap;
        }
        attachments_bottom = file_y + file_height;
        if (remove_file >= 0) {
            post_.attachments.erase(post_.attachments.begin() + remove_file);
        }
    }

    // Anonymous toggle -------------------------------------------------------
    const float anonymous_y =
        std::max(height * 0.9174f, attachments_bottom + 14.0f * s);
    const std::string anonymous_label = "Contribute anonymously";
    const ImVec2 anonymous_text = measureSized(body_font, anonymous_size, anonymous_label);
    const float checkbox_size = 12.0f * s;
    const float checkbox_x = compose_x + anonymous_text.x + 12.0f * s;
    const float checkbox_y = anonymous_y + (anonymous_text.y - checkbox_size) * 0.5f;

    ImGui::SetCursorScreenPos(ImVec2(compose_x - 4.0f * s, anonymous_y - 6.0f * s));
    ImGui::PushID("##post_anonymous");
    const bool anonymous_clicked = ImGui::InvisibleButton(
        "##anonymous",
        ImVec2(anonymous_text.x + 20.0f * s + checkbox_size,
               std::max(anonymous_text.y, checkbox_size) + 12.0f * s));
    const bool anonymous_hovered = ImGui::IsItemHovered();
    ImGui::PopID();
    if (anonymous_hovered) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    if (anonymous_clicked) {
        post_.anonymous = !post_.anonymous;
    }

    textSized(draw_list, body_font, anonymous_size, ImVec2(compose_x, anonymous_y), body_text,
              anonymous_label);
    const ImVec2 checkbox_min(checkbox_x, checkbox_y);
    const ImVec2 checkbox_max(checkbox_x + checkbox_size, checkbox_y + checkbox_size);
    draw_list->AddRectFilled(checkbox_min, checkbox_max,
                             anonymous_hovered ? IM_COL32(238, 238, 238, 255) : field_fill,
                             1.0f * s);
    draw_list->AddRect(checkbox_min, checkbox_max, IM_COL32(158, 158, 158, 255), 1.0f * s, 0,
                       1.0f * s);
    if (post_.anonymous) {
        draw_list->AddLine(ImVec2(checkbox_min.x + 2.5f * s, checkbox_min.y + 6.0f * s),
                           ImVec2(checkbox_min.x + 5.0f * s, checkbox_min.y + 9.0f * s),
                           IM_COL32(20, 20, 20, 255), 1.6f * s);
        draw_list->AddLine(ImVec2(checkbox_min.x + 5.0f * s, checkbox_min.y + 9.0f * s),
                           ImVec2(checkbox_min.x + 9.5f * s, checkbox_min.y + 3.0f * s),
                           IM_COL32(20, 20, 20, 255), 1.6f * s);
    }

    // ---- Account menu -------------------------------------------------------
    if (menu_clicked && post_guard_frames_ <= 0) {
        ImGui::OpenPopup("##post_menu_popup");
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
    if (ImGui::BeginPopup("##post_menu_popup")) {
        ImDrawList* menu_draw_list = ImGui::GetWindowDrawList();
        const ImVec2 block = ImGui::GetCursorScreenPos();
        const float avatar_menu = 34.0f * s;
        ui::avatar(menu_draw_list, block, block + ImVec2(avatar_menu, avatar_menu), user_avatar_,
                   theme_, s);

        const std::string name = current_user_.full_name.empty() ? current_user_.username
                                                                 : current_user_.full_name;
        textSized(menu_draw_list, fonts_.serif_body, 16.0f * s,
                  ImVec2(block.x + avatar_menu + 12.0f * s, block.y + 1.0f * s),
                  theme_.colors.text, name);
        textSized(menu_draw_list, fonts_.sans_small, 11.5f * s,
                  ImVec2(block.x + avatar_menu + 12.0f * s, block.y + 21.0f * s),
                  theme_.colors.text_muted, "@" + current_user_.username);
        ImGui::Dummy(ImVec2(0.0f, avatar_menu + 2.0f * s));

        if (current_user_.is_official && !current_user_.badge_number.empty()) {
            textSized(menu_draw_list, fonts_.sans_small, 11.0f * s,
                      ImGui::GetCursorScreenPos(), theme_.colors.text_faint,
                      "Official · Badge " + current_user_.badge_number);
            ImGui::Dummy(ImVec2(0.0f, 16.0f * s));
        }

        ImGui::Separator();
        if (ImGui::Selectable("Back to home")) {
            go_home = true;
        }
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
    } else if (go_home) {
        page_ = Page::Main;
        main_guard_frames_ = 3;
    }

    if (post_guard_frames_ > 0) {
        --post_guard_frames_;
    }
}
