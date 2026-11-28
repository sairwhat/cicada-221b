#include "app.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>

#include "globe.h"
#include "widgets.h"

void App::drawRegister() {
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    const float width = display.x;
    const float height = display.y;
    const float s = ui_scale_;
    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    draw_list->AddRectFilled(ImVec2(0, 0), display, theme_.colors.background);
    drawGlobe(draw_list, ImVec2(width * 0.5f, height * 0.5f), height * 0.68f, time_,
              theme_.globe, 0.95f);
    draw_list->AddRectFilled(ImVec2(0, 0), display, IM_COL32(0, 0, 0, 150));

    const float dialog_w = 1000.0f * s;
    const float dialog_h = 532.0f * s;
    const float dx = (width - dialog_w) * 0.5f;
    const float dy = (height - dialog_h) * 0.5f;
    const float rounding = 10.0f * s;
    const float titlebar_h = 48.0f * s;

    ui::softShadow(draw_list, ImVec2(dx, dy), ImVec2(dx + dialog_w, dy + dialog_h), rounding,
                   26.0f * s);

    draw_list->AddRectFilled(ImVec2(dx, dy), ImVec2(dx + dialog_w, dy + dialog_h),
                             IM_COL32(6, 6, 6, 255), rounding);
    draw_list->AddRectFilled(ImVec2(dx, dy), ImVec2(dx + dialog_w, dy + titlebar_h),
                             IM_COL32(27, 27, 27, 255), rounding, ImDrawFlags_RoundCornersTop);
    draw_list->AddLine(ImVec2(dx + 1.0f, dy + titlebar_h),
                       ImVec2(dx + dialog_w - 1.0f, dy + titlebar_h),
                       IM_COL32(255, 255, 255, 22), 1.0f);
    draw_list->AddRect(ImVec2(dx, dy), ImVec2(dx + dialog_w, dy + dialog_h),
                       theme_.colors.border, rounding, 0, 1.0f);

    // macOS-style traffic lights (the red one closes the dialog).
    const float light_y = dy + 24.0f * s;
    static const ImU32 light_colors[3] = {IM_COL32(255, 95, 87, 255),
                                          IM_COL32(254, 188, 46, 255),
                                          IM_COL32(40, 200, 64, 255)};
    bool close_from_light = false;
    for (int i = 0; i < 3; ++i) {
        const ImVec2 center(dx + (26.0f + 24.0f * static_cast<float>(i)) * s, light_y);
        if (i == 0) {
            ImGui::SetCursorScreenPos(center - ImVec2(11.0f * s, 11.0f * s));
            close_from_light = ImGui::InvisibleButton("##traffic_close", ImVec2(22.0f * s, 22.0f * s));
        }
        const bool hovered = i == 0 && ImGui::IsItemHovered();
        draw_list->AddCircleFilled(center, (hovered ? 8.4f : 7.4f) * s, light_colors[i], 32);
        draw_list->AddCircle(center, (hovered ? 8.4f : 7.4f) * s, IM_COL32(0, 0, 0, 70), 32,
                             1.0f * s);
    }

    // Windows-style controls on the right.
    const float controls_y = light_y;
    const float close_x = dx + dialog_w - 27.0f * s;
    ImGui::SetCursorScreenPos(ImVec2(close_x - 12.0f * s, controls_y - 12.0f * s));
    const bool close_pressed =
        ImGui::InvisibleButton("##window_close", ImVec2(24.0f * s, 24.0f * s));
    const bool close_hover = ImGui::IsItemHovered();
    if (close_hover) {
        draw_list->AddRectFilled(ImVec2(close_x - 12.0f * s, controls_y - 12.0f * s),
                                 ImVec2(close_x + 12.0f * s, controls_y + 12.0f * s),
                                 IM_COL32(255, 255, 255, 24), 3.0f * s);
    }
    const float icon = 4.6f * s;
    draw_list->AddLine(ImVec2(close_x - icon, controls_y - icon),
                       ImVec2(close_x + icon, controls_y + icon), theme_.colors.text_muted,
                       1.2f * s);
    draw_list->AddLine(ImVec2(close_x - icon, controls_y + icon),
                       ImVec2(close_x + icon, controls_y - icon), theme_.colors.text_muted,
                       1.2f * s);

    const float maximize_x = close_x - 28.0f * s;
    draw_list->AddRect(ImVec2(maximize_x - 4.5f * s, controls_y - 4.5f * s),
                       ImVec2(maximize_x + 4.5f * s, controls_y + 4.5f * s),
                       theme_.colors.text_muted, 1.0f * s, 0, 1.2f * s);
    const float minimize_x = close_x - 56.0f * s;
    draw_list->AddLine(ImVec2(minimize_x - 5.5f * s, controls_y),
                       ImVec2(minimize_x + 5.5f * s, controls_y), theme_.colors.text_muted,
                       1.2f * s);

    // Header row.
    ui::text(draw_list, fonts_.serif_body, ImVec2(dx + 36.0f * s, dy + 66.0f * s),
             theme_.colors.text, "Sign up");

    const std::string wordmark = "Cicada 221B";
    const float wordmark_w = ui::measure(fonts_.serif_title, wordmark).x;
    const float logo_h = 25.0f * s;
    const float logo_w = logo_h * (485.0f / 186.0f);
    const float gap = 10.0f * s;
    const float group_w = logo_w + gap + wordmark_w;
    const float group_x = dx + (dialog_w - group_w) * 0.5f;
    const float group_y = dy + 60.0f * s;
    if (logo_.valid()) {
        draw_list->AddImage(logo_.id(), ImVec2(group_x, group_y),
                            ImVec2(group_x + logo_w, group_y + logo_h));
    }
    ui::text(draw_list, fonts_.serif_title,
             ImVec2(group_x + logo_w + gap,
                    group_y + (logo_h - fonts_.serif_title->LegacySize) * 0.5f),
             theme_.colors.text, wordmark);

    const float left = dx + 69.0f * s;
    const float left_w = 442.0f * s;
    const float right = dx + 698.0f * s;
    const float right_w = 244.0f * s;
    const float input_h = 26.0f * s;
    const float label_h = fonts_.serif_small->LegacySize;
    const float label_gap = 3.0f * s;
    const float row_pitch = 58.0f * s;
    float y = dy + 126.0f * s;

    auto label = [&](float x, float top, const char* value) {
        ui::text(draw_list, fonts_.serif_small, ImVec2(x, top), theme_.colors.text, value);
    };
    auto field = [&](const char* id, float x, float top, float w, std::string& value,
                     const char* hint, bool password, bool disabled) {
        ImGui::SetCursorScreenPos(ImVec2(x, top));
        ui::inputField(id, value, hint, static_cast<ImTextureID>(0), password, w, input_h,
                       fonts_.sans, theme_, fieldError(id), disabled, true);
    };

    const bool popup_open = ImGui::IsPopupOpen(
        "", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
    bool submit = false;
    bool go_login = false;

    // Left column.
    label(left, y, "Full Name:");
    field("reg_full_name", left, y + label_h + label_gap, left_w, register_.full_name,
          "First and last name", false, false);
    y += row_pitch;

    label(left, y, "Email Address:");
    field("reg_email", left, y + label_h + label_gap, left_w, register_.email, "youremail@gmail.com",
          false, false);
    y += row_pitch;

    label(left, y, "Confirm Email Address:");
    field("reg_confirm_email", left, y + label_h + label_gap, left_w, register_.confirm_email,
          "youremail@gmail.com", false, false);
    y += row_pitch;

    label(left, y, "Date of Birth:");
    {
        const ImVec2 field_pos(left, y + label_h + label_gap);
        static const char* short_months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                             "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
        char date_buffer[32] = "-- Select --";
        if (register_.dob_set) {
            std::snprintf(date_buffer, sizeof(date_buffer), "%d %s %d", register_.dob_day,
                          short_months[std::clamp(register_.dob_month, 1, 12) - 1],
                          register_.dob_year);
        }
        ImGui::SetCursorScreenPos(field_pos);
        if (ui::selectField("reg_dob", date_buffer, !register_.dob_set, left_w, input_h,
                            fonts_.sans, theme_, fieldError("dob"))) {
            ImGui::OpenPopup("##dob_popup");
        }
        ui::calendarPopup("##dob_popup", field_pos, input_h, register_.dob_year,
                          register_.dob_month, register_.dob_day, register_.dob_set, fonts_,
                          theme_, s);
    }
    y += row_pitch;

    label(left, y, "Are you an official?");
    label(left + 203.0f * s, y, "If Yes, Enter your Badge number:");
    {
        const ImVec2 official_pos(left, y + label_h + label_gap);
        const char* official_preview = !register_.official_chosen
                                           ? "-- Select --"
                                           : (register_.official ? "Yes" : "No");
        ImGui::SetCursorScreenPos(official_pos);
        if (ui::selectField("reg_official", official_preview, !register_.official_chosen,
                            168.0f * s, input_h, fonts_.sans, theme_, fieldError("official"))) {
            ImGui::OpenPopup("##official_popup");
        }

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6.0f * s, 6.0f * s));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 4.0f * s);
        ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.0f);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, theme_.colors.surface_raised);
        ImGui::PushStyleColor(ImGuiCol_Border, theme_.colors.border);
        ImGui::SetNextWindowPos(ImVec2(official_pos.x, official_pos.y + input_h + 4.0f * s));
        ImGui::SetNextWindowSize(ImVec2(168.0f * s, 0.0f));
        ImGui::PushFont(fonts_.serif_body, fonts_.serif_body->LegacySize);
        if (ImGui::BeginPopup("##official_popup")) {
            if (ImGui::Selectable("Yes", register_.official_chosen && register_.official)) {
                register_.official = true;
                register_.official_chosen = true;
                ImGui::CloseCurrentPopup();
            }
            if (ImGui::Selectable("No", register_.official_chosen && !register_.official)) {
                register_.official = false;
                register_.official_chosen = true;
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
        ImGui::PopFont();
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(3);

        field("reg_badge", left + 203.0f * s, official_pos.y, 239.0f * s,
              register_.badge_number, "Badge number", false, !register_.official);
    }
    y += row_pitch;

    label(left, y, "Code:");
    field("reg_code", left, y + label_h + label_gap, 168.0f * s, register_.access_code,
          "Put N/A if not applicable", false, false);

    // Right column.
    const float avatar_size = 132.0f * s;
    const float avatar_x = right + (right_w - avatar_size) * 0.5f;
    const float avatar_y = dy + 82.0f * s;
    ui::avatar(draw_list, ImVec2(avatar_x, avatar_y),
               ImVec2(avatar_x + avatar_size, avatar_y + avatar_size), register_avatar_, theme_, s);

    const float upload_w = 150.0f * s;
    const float upload_h = 27.0f * s;
    ImGui::SetCursorScreenPos(
        ImVec2(right + (right_w - upload_w) * 0.5f, avatar_y + avatar_size + 18.0f * s));
    if (ui::button("reg_upload", "Upload Picture", fonts_.serif_small,
                   ImVec2(upload_w, upload_h), theme_, false)) {
        const std::string picked = pickImageFile();
        if (!picked.empty()) {
            Texture loaded = loadTexture(device_, app_paths::fromUtf8(picked));
            if (loaded.valid()) {
                releaseTexture(register_avatar_);
                register_avatar_ = loaded;
                register_.avatar_source = picked;
            } else {
                showToast("That image could not be loaded.", false);
            }
        }
    }

    float ry = dy + 266.0f * s;
    label(right, ry, "Username:");
    field("reg_username", right, ry + label_h + label_gap, right_w, register_.username,
          "detective_name", false, false);
    ry += row_pitch;

    label(right, ry, "Password:");
    field("reg_password", right, ry + label_h + label_gap, right_w, register_.password,
          "At least 8 characters", true, false);
    ry += row_pitch;

    label(right, ry, "Confirm Password:");
    field("reg_confirm_password", right, ry + label_h + label_gap, right_w,
          register_.confirm_password, "Repeat your password", true, false);

    // Bottom row.
    const float bottom_y = dy + dialog_h - 50.0f * s;
    if (!register_.error.empty()) {
        ui::text(draw_list, fonts_.sans_small, ImVec2(left, bottom_y), theme_.colors.error,
                 register_.error);
    } else {
        const std::string prompt = "Already have an account? ";
        ui::text(draw_list, fonts_.serif_small, ImVec2(left, bottom_y - 2.0f * s),
                 theme_.colors.text_muted, prompt);
        const float prompt_w = ui::measure(fonts_.serif_small, prompt).x;
        go_login = ui::link("reg_login", fonts_.serif_small, "Log in.",
                            ImVec2(left + prompt_w, bottom_y - 2.0f * s),
                            theme_.colors.text, theme_.colors.accent);
    }

    const float submit_w = 190.0f * s;
    const float submit_h = 34.0f * s;
    ImGui::SetCursorScreenPos(
        ImVec2(dx + dialog_w - 69.0f * s - submit_w, dy + dialog_h - 55.0f * s));
    if (ui::button("reg_submit", "Create account", fonts_.serif_body,
                   ImVec2(submit_w, submit_h), theme_, true)) {
        submit = true;
    }

    if (ImGui::IsKeyPressed(ImGuiKey_Enter) && !popup_open) {
        submit = true;
    }

    if (close_from_light || close_pressed || go_login) {
        openLogin();
    } else if (submit) {
        submitRegister();
    }
}
