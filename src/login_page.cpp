#include "app.h"

#include <algorithm>

#include "globe.h"
#include "widgets.h"

void App::drawLogin() {
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    const float width = display.x;
    const float height = display.y;
    const float s = ui_scale_;
    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    draw_list->AddRectFilled(ImVec2(0, 0), display, theme_.colors.background);

    // The globe is drawn procedurally so it stays crisp at any window size.
    drawGlobe(draw_list, ImVec2(width * 0.69f, height * 0.50f), height * 0.435f, time_,
              theme_.globe);

    const float column_width = std::clamp(width * 0.234f, 260.0f * s, 340.0f * s);
    const float column_x = width * 0.0545f;
    const float label_height = fonts_.serif_small->LegacySize;
    const float input_height = 34.0f * s;
    const float field_block = label_height + 4.0f * s + input_height;
    const float logo_width = std::min(column_width * 0.56f, 158.0f * s);
    const float logo_height = logo_width * (186.0f / 485.0f);
    const float title_height = fonts_.serif_big->LegacySize;

    const float total_height = logo_height + 18.0f * s + title_height + 30.0f * s +
                               field_block + 13.0f * s + field_block + 14.0f * s + 35.0f * s +
                               6.0f * s + 18.0f * s + 5.0f * s + 16.0f * s;
    float y = (height - total_height) * 0.5f;

    if (logo_.valid()) {
        const ImVec2 logo_min(column_x + (column_width - logo_width) * 0.5f, y);
        draw_list->AddImage(logo_.id(), logo_min,
                            logo_min + ImVec2(logo_width, logo_height));
    }
    y += logo_height + 18.0f * s;

    ui::textCentered(draw_list, fonts_.serif_big, column_x + column_width * 0.5f, y,
                     theme_.colors.text, "Cicada 221B");
    y += title_height + 30.0f * s;

    ui::text(draw_list, fonts_.serif_small, ImVec2(column_x, y), theme_.colors.text, "Email:");
    ImGui::SetCursorScreenPos(ImVec2(column_x, y + label_height + 4.0f * s));
    ui::inputField("login_email", login_.email, "youremail@gmail.com",
                   icon_user_.valid() ? icon_user_.id() : static_cast<ImTextureID>(0), false,
                   column_width, input_height, fonts_.sans, theme_);
    y += field_block + 13.0f * s;

    ui::text(draw_list, fonts_.serif_small, ImVec2(column_x, y), theme_.colors.text, "Password:");
    ImGui::SetCursorScreenPos(ImVec2(column_x, y + label_height + 4.0f * s));
    ui::inputField("login_password", login_.password, "typeinyourpasswordhere123",
                   icon_lock_.valid() ? icon_lock_.id() : static_cast<ImTextureID>(0), true,
                   column_width, input_height, fonts_.sans, theme_);
    y += field_block + 14.0f * s;

    bool submit = false;
    ImGui::SetCursorScreenPos(ImVec2(column_x, y));
    if (ui::button("login_submit", "Login", fonts_.serif_body,
                   ImVec2(column_width, 35.0f * s), theme_, true)) {
        submit = true;
    }
    y += 35.0f * s + 6.0f * s;

    if (!login_.error.empty()) {
        ui::text(draw_list, fonts_.sans_small, ImVec2(column_x + 2.0f * s, y),
                 theme_.colors.error, login_.error);
    }
    y += 18.0f * s + 5.0f * s;

    const std::string prompt = "Don't have an account? ";
    const std::string action = "Sign up.";
    const ImVec2 prompt_size = ui::measure(fonts_.serif_small, prompt);
    const ImVec2 action_size = ui::measure(fonts_.serif_small, action);
    const float line_width = prompt_size.x + action_size.x;
    const float line_x = column_x + (column_width - line_width) * 0.5f;
    ui::text(draw_list, fonts_.serif_small, ImVec2(line_x, y), theme_.colors.text, prompt);
    bool go_register = ui::link("login_register", fonts_.serif_small, action,
                                ImVec2(line_x + prompt_size.x, y), theme_.colors.text,
                                theme_.colors.accent);

    if (ImGui::IsKeyPressed(ImGuiKey_Enter) &&
        !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel)) {
        submit = true;
    }

    if (go_register) {
        openRegister();
    } else if (submit) {
        submitLogin();
    }
}
