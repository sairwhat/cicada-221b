#include "app.h"

#include <algorithm>
#include <cfloat>

namespace {

float pageScale() {
    const auto size = ImGui::GetIO().DisplaySize;
    return std::min(size.x / 1280.0f, size.y / 720.0f);
}

// Scope the archive's monochrome styling so authentication and POST retain
// their reference designs, including when navigation happens during a frame.
struct SectionStyle {
    SectionStyle(const Theme& theme, const Fonts& fonts, float s) {
        const auto& c = theme.colors;
        ImGui::PushFont(fonts.sans_regular ? fonts.sans_regular : fonts.sans, 16 * s);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12 * s, 8 * s));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(12 * s, 12 * s));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20 * s, 18 * s));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 4 * s);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 3 * s);
        ImGui::PushStyleColor(ImGuiCol_Text, c.text);
        ImGui::PushStyleColor(ImGuiCol_TextDisabled, c.text_muted);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, c.surface);
        ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(76, 76, 78, 255));
        ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(35, 35, 37, 255));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, IM_COL32(58, 58, 60, 255));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, IM_COL32(72, 72, 74, 255));
        ImGui::PushStyleColor(ImGuiCol_Header, IM_COL32(35, 35, 37, 255));
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, IM_COL32(29, 29, 31, 255));
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, IM_COL32(45, 45, 47, 255));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(25, 25, 27, 255));
        ImGui::PushStyleColor(ImGuiCol_CheckboxSelectedBg, IM_COL32(55, 55, 57, 255));
        ImGui::PushStyleColor(ImGuiCol_CheckMark, c.text);
        ImGui::PushStyleColor(ImGuiCol_NavCursor, c.border_hover);
    }
    ~SectionStyle() {
        ImGui::PopStyleColor(14);
        ImGui::PopStyleVar(5);
        ImGui::PopFont();
    }
};

void heading(ImFont* font, float size, const char* value) {
    ImGui::PushFont(font, size);
    ImGui::PushTextWrapPos(0);
    ImGui::TextUnformatted(value);
    ImGui::PopTextWrapPos();
    ImGui::PopFont();
}

void paragraph(const char* value) {
    ImGui::PushTextWrapPos(0);
    ImGui::TextUnformatted(value);
    ImGui::PopTextWrapPos();
}

std::string fit(ImFont* font, float size, std::string text, float width) {
    if (font->CalcTextSizeA(size, FLT_MAX, 0, text.c_str()).x <= width) return text;
    while (!text.empty()) {
        std::size_t end = text.size() - 1;
        while (end > 0 && (static_cast<unsigned char>(text[end]) & 0xc0) == 0x80) --end;
        text.resize(end);
        if (font->CalcTextSizeA(size, FLT_MAX, 0, (text + "...").c_str()).x <= width) break;
    }
    return text + "...";
}

std::string filedAt(const posts::Post& post) {
    if (post.created_at.empty()) return "Date unknown";
    std::string value = post.created_at.substr(0, 16);
    std::replace(value.begin(), value.end(), 'T', ' ');
    return value + " UTC";
}

} // namespace

App::SectionAction App::drawSectionHeader(const char* section) {
    const float s = pageScale();
    const auto display = ImGui::GetIO().DisplaySize;
    const float margin = 36 * s;
    auto* draw = ImGui::GetWindowDrawList();
    const auto& c = theme_.colors;
    draw->AddRectFilled(ImVec2(0, 0), display, c.background);
    SectionAction action = SectionAction::None;
    ImGui::SetCursorScreenPos(ImVec2(margin - 8 * s, 23 * s));
    if (ImGui::InvisibleButton("##section_menu", ImVec2(34 * s, 32 * s)))
        ImGui::OpenPopup("##section_account");
    if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    for (int i = 0; i < 3; ++i)
        draw->AddLine(ImVec2(margin, (31 + i * 6) * s),
                      ImVec2(margin + 23 * s, (31 + i * 6) * s), c.text, 1.7f * s);
    if (logo_.valid())
        draw->AddImage(logo_.id(), ImVec2(margin + 34 * s, 25 * s),
                      ImVec2(margin + 112 * s, 55 * s), ImVec2(0, 0), ImVec2(1, 1),
                      IM_COL32(235, 235, 235, 255));
    draw->AddText(fonts_.serif_title, 25 * s, ImVec2(margin + 128 * s, 25 * s),
                  c.text, "Cicada 221B");
    draw->AddText(fonts_.sans_small, 13 * s, ImVec2(margin + 303 * s, 35 * s),
                  c.text_muted, section);
    draw->AddLine(ImVec2(margin, 76 * s), ImVec2(display.x - margin, 76 * s),
                  IM_COL32(55, 55, 57, 255));

    ImGui::SetCursorScreenPos(ImVec2(display.x - margin - 416 * s, 25 * s));
    if (ImGui::Button("Back to home", ImVec2(134 * s, 34 * s))) action = SectionAction::Home;
    ImGui::SameLine();
    if (ImGui::Button("Browse cases", ImVec2(134 * s, 34 * s))) action = SectionAction::Search;
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, c.button);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, c.button_hover);
    ImGui::PushStyleColor(ImGuiCol_Text, c.button_text);
    if (ImGui::Button("+ New case", ImVec2(124 * s, 34 * s))) action = SectionAction::Post;
    ImGui::PopStyleColor(3);

    ImGui::SetNextWindowPos(ImVec2(margin, 60 * s), ImGuiCond_Appearing);
    if (ImGui::BeginPopup("##section_account")) {
        ImGui::TextUnformatted(current_user_.full_name.empty()
                                   ? current_user_.username.c_str() : current_user_.full_name.c_str());
        ImGui::Separator();
        if (ImGui::Selectable("Home")) action = SectionAction::Home;
        if (ImGui::Selectable("Case archive")) action = SectionAction::Search;
        if (ImGui::Selectable("Latest")) action = SectionAction::Latest;
        if (ImGui::Selectable("About us")) action = SectionAction::About;
        ImGui::Separator();
        if (ImGui::Selectable("Sign out")) action = SectionAction::SignOut;
        ImGui::EndPopup();
    }
    return action;
}

void App::navigateSection(SectionAction action) {
    switch (action) {
        case SectionAction::Home:
            page_ = Page::Main;
            main_guard_frames_ = 3;
            break;
        case SectionAction::Search: openSearch(); break;
        case SectionAction::Post: openPost(); break;
        case SectionAction::About: page_ = Page::About; break;
        case SectionAction::Latest: page_ = Page::Latest; break;
        case SectionAction::SignOut:
            releaseTexture(user_avatar_);
            current_user_ = {};
            resetPostDraft();
            search_ = {};
            selected_case_.clear();
            search_open_case_ = false;
            latest_attachments_only_ = false;
            page_ = Page::Login;
            login_.password.clear();
            login_.error.clear();
            showToast("Signed out.", true);
            break;
        case SectionAction::None: break;
    }
}

void App::drawAbout() {
    const float s = pageScale();
    const auto display = ImGui::GetIO().DisplaySize;
    SectionStyle style(theme_, fonts_, s);
    SectionAction action = drawSectionHeader("/ ABOUT US");
    ImGui::SetCursorScreenPos(ImVec2(36 * s, 96 * s));
    if (ImGui::BeginChild("##about_content", ImVec2(display.x - 72 * s, display.y - 116 * s))) {
        ImGui::TextDisabled("THE PEOPLE & IDEAS BEHIND CICADA 221B");
        ImGui::Spacing();
        if (ImGui::BeginTable("##about_hero", 2, ImGuiTableFlags_SizingStretchProp)) {
            ImGui::TableSetupColumn("Story", 0, 1.6f);
            ImGui::TableSetupColumn("Creator", 0, 1.0f);
            ImGui::TableNextColumn();
            heading(fonts_.serif_big, 49 * s, "Curiosity. Codes.\nA case to solve.");
            ImGui::Spacing();
            paragraph("Cicada 221B is a space for curious minds to record accounts, "
                      "collect evidence and follow the details that others might overlook.");
            ImGui::Spacing();
            ImGui::PushStyleColor(ImGuiCol_Text, theme_.colors.text_muted);
            paragraph("Rooted primarily in the mystery of Cicada 3301, with a touch "
                      "of Sherlock Holmes' careful observation and deduction.");
            ImGui::PopStyleColor();
            ImGui::TableNextColumn();
            if (ImGui::BeginChild("##creator", ImVec2(0, 235 * s), ImGuiChildFlags_Borders)) {
                ImGui::TextDisabled("PROGRAM CREATOR");
                ImGui::Spacing();
                heading(fonts_.serif_big, 30 * s, "Angela Faye Nicole S. Lopez");
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();
                paragraph("The mind behind Cicada 221B.");
                ImGui::TextDisabled("An independent desktop project.");
            }
            ImGui::EndChild();
            ImGui::EndTable();
        }
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        ImGui::TextDisabled("THE INSPIRATION / THE CRAFT");
        ImGui::Spacing();
        if (ImGui::BeginTable("##about_cards", 3, ImGuiTableFlags_SizingStretchSame)) {
            const char* labels[] = {"01 / PRIMARY INFLUENCE", "02 / THE DETECTIVE'S EYE", "03 / BUILT WITH"};
            const char* titles[] = {"Cicada 3301", "Sherlock Holmes", "Simple tools. Real clues."};
            const char* copy[] = {
                "The central inspiration: cryptic clues, layered puzzles and the pull of "
                "an unanswered question. Its atmosphere of discovery shapes the identity "
                "of Cicada 221B.",
                "The 221B in our name nods to Baker Street. Observation, evidence and "
                "thoughtful deduction guide how accounts become cases worth exploring.",
                "C++20 powers the application. Dear ImGui builds the interface, "
                "nlohmann/json stores accounts and cases, and Win32 / Direct3D 11 "
                "bring it to the Windows desktop."
            };
            for (int i = 0; i < 3; ++i) {
                ImGui::TableNextColumn();
                ImGui::PushID(i);
                if (ImGui::BeginChild("##inspiration", ImVec2(0, 207 * s), ImGuiChildFlags_Borders)) {
                    ImGui::PushFont(fonts_.sans_small, 12 * s);
                    ImGui::TextDisabled("%s", labels[i]);
                    ImGui::PopFont();
                    ImGui::Spacing();
                    heading(fonts_.serif_body, 25 * s, titles[i]);
                    ImGui::Spacing();
                    paragraph(copy[i]);
                }
                ImGui::EndChild();
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, theme_.colors.text_muted);
        paragraph("Inspired, not affiliated. Cicada 221B has no affiliation with Cicada 3301. "
                  "Cases and files are stored locally; publishing here does not upload them to a public service.");
        ImGui::PopStyleColor();
    }
    ImGui::EndChild();
    navigateSection(action);
}

void App::drawLatest() {
    const float s = pageScale();
    const auto display = ImGui::GetIO().DisplaySize;
    const float margin = 36 * s;
    const float width = display.x - 2 * margin;
    const auto& c = theme_.colors;
    ImFont* body = fonts_.sans_regular ? fonts_.sans_regular : fonts_.sans;
    SectionStyle style(theme_, fonts_, s);
    SectionAction action = drawSectionHeader("/ LATEST");
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddText(body, 12 * s, ImVec2(margin, 96 * s), c.text_muted, "RECENTLY FILED / NEWEST FIRST");
    draw->AddText(fonts_.serif_big, 39 * s, ImVec2(margin, 113 * s), c.text, "The latest leads.");
    draw->AddText(body, 15 * s, ImVec2(margin, 158 * s), c.text_muted,
                  "Fresh accounts. New evidence. Pick up the thread.");

    ImGui::SetCursorScreenPos(ImVec2(margin, 196 * s));
    bool reset_scroll = ImGui::Checkbox("With attachments", &latest_attachments_only_);
    ImGui::SameLine();
    if (ImGui::Button("Refresh archive", ImVec2(150 * s, 32 * s))) {
        posts::Store refreshed;
        if (refreshed.load(app_paths::file("data/posts.json"))) {
            posts_ = std::move(refreshed);
            reset_scroll = true;
            showToast("Latest cases refreshed.", true);
        } else {
            showToast("Could not read the archive. Keeping the current cases.", false);
        }
    }

    const auto& all = posts_.posts();
    cases::Filter filter;
    filter.with_attachments = latest_attachments_only_;
    const auto recent = cases::search(all, filter, current_user_.username);
    const auto file_cases = std::count_if(all.begin(), all.end(), [](const auto& post) {
        return !post.attachments.empty();
    });
    const float feed_w = width * 0.7f;
    const float top = 248 * s;
    const float height = display.y - top - 26 * s;
    std::string open_id;
    ImGui::SetCursorScreenPos(ImVec2(margin, top));
    if (ImGui::BeginChild("##latest_feed", ImVec2(feed_w, height), ImGuiChildFlags_Borders)) {
        if (reset_scroll) ImGui::SetScrollY(0);
        ImGui::TextDisabled("%zu %s", recent.size(), recent.size() == 1 ? "CASE" : "CASES");
        ImGui::Separator();
        ImGui::Spacing();
        if (recent.empty()) {
            heading(fonts_.serif_big, 29 * s, all.empty() ? "The next lead could be yours."
                                                        : "No attached evidence yet.");
            paragraph(all.empty() ? "Publish your first account to begin the case timeline."
                                  : "Turn off the attachment filter to see every recent case.");
            if (ImGui::Button(all.empty() ? "Create the first case" : "Show all cases")) {
                if (all.empty()) action = SectionAction::Post;
                else latest_attachments_only_ = false;
            }
        }
        ImGuiListClipper clipper;
        const float row_h = 176 * s;
        clipper.Begin(static_cast<int>(recent.size()), row_h + ImGui::GetStyle().ItemSpacing.y);
        while (clipper.Step()) {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                const auto& post = all[recent[static_cast<std::size_t>(row)]];
                ImGui::PushID(post.id.c_str());
                const auto min = ImGui::GetCursorScreenPos();
                const float row_w = ImGui::GetContentRegionAvail().x;
                if (ImGui::Selectable("##latest_case", false, 0, ImVec2(row_w, row_h))) open_id = post.id;
                if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                auto* feed_draw = ImGui::GetWindowDrawList();
                const float x = min.x + 22 * s;
                const float text_w = row_w - 36 * s;
                feed_draw->PushClipRect(min, min + ImVec2(row_w, row_h), true);
                feed_draw->AddCircleFilled(ImVec2(min.x + 6 * s, min.y + 16 * s), 2.5f * s, c.text);
                feed_draw->AddLine(ImVec2(min.x + 6 * s, min.y + 28 * s),
                                   ImVec2(min.x + 6 * s, min.y + row_h - 8 * s),
                                   IM_COL32(65, 65, 67, 255));
                const std::string meta = filedAt(post) + "  /  " + cases::author(post);
                feed_draw->AddText(body, 13 * s, ImVec2(x, min.y + 8 * s), c.text_muted,
                                   fit(body, 13 * s, meta, text_w).c_str());
                feed_draw->AddText(fonts_.serif_body, 25 * s, ImVec2(x, min.y + 34 * s), c.text,
                                   fit(fonts_.serif_body, 25 * s, cases::title(post), text_w).c_str());
                std::string excerpt = post.description;
                std::replace(excerpt.begin(), excerpt.end(), '\n', ' ');
                std::replace(excerpt.begin(), excerpt.end(), '\r', ' ');
                feed_draw->PushClipRect(ImVec2(x, min.y + 70 * s),
                                       ImVec2(x + text_w, min.y + 102 * s), true);
                feed_draw->AddText(body, 15 * s, ImVec2(x, min.y + 70 * s), c.text_muted,
                                   excerpt.c_str(), nullptr, text_w);
                feed_draw->PopClipRect();
                std::string tags;
                for (const auto& tag : post.tags) tags += (tags.empty() ? "#" : "  #") + tag;
                feed_draw->AddText(body, 13 * s, ImVec2(x, min.y + 115 * s), c.text_muted,
                                   fit(body, 13 * s, tags.empty() ? "No tags" : tags, text_w).c_str());
                const std::string footer = std::to_string(post.attachments.size()) +
                    (post.attachments.size() == 1 ? " attachment" : " attachments") + "   /   View case >";
                feed_draw->AddText(body, 14 * s, ImVec2(x, min.y + 145 * s), c.text, footer.c_str());
                feed_draw->PopClipRect();
                ImGui::PopID();
            }
        }
    }
    ImGui::EndChild();
    ImGui::SetCursorScreenPos(ImVec2(margin + feed_w + 18 * s, top));
    if (ImGui::BeginChild("##latest_overview", ImVec2(width - feed_w - 18 * s, height),
                          ImGuiChildFlags_Borders)) {
        ImGui::TextDisabled("ON THE RECORD");
        ImGui::Spacing();
        heading(fonts_.serif_big, 42 * s, std::to_string(all.size()).c_str());
        ImGui::TextDisabled("Cases in the archive");
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        ImGui::Text("%zu with attached evidence", static_cast<std::size_t>(file_cases));
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        heading(fonts_.serif_body, 25 * s, "Looking for a specific lead?");
        ImGui::Spacing();
        paragraph("Search the full archive by description, tag, case ID or filename.");
        ImGui::Spacing();
        if (ImGui::Button("Search the archive", ImVec2(-1, 34 * s))) action = SectionAction::Search;
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, c.text_muted);
        paragraph("A local timeline of published cases, not a live news service. "
                  "Dates are shown in UTC. Anonymous authors stay anonymous.");
        ImGui::PopStyleColor();
    }
    ImGui::EndChild();
    if (!open_id.empty()) openCase(open_id);
    else navigateSection(action);
}
