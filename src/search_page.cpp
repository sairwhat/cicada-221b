#include "app.h"

#include <algorithm>
#include <cfloat>
#include <cstdint>
#include <filesystem>
#include <windows.h>
#include <shellapi.h>

#include "imgui_stdlib.h"

namespace {

std::string fit(ImFont* font, float size, std::string text, float width) {
    if (font->CalcTextSizeA(size, FLT_MAX, 0, text.c_str()).x <= width) return text;
    while (!text.empty()) {
        std::size_t last = text.size() - 1;
        while (last > 0 && (static_cast<unsigned char>(text[last]) & 0xc0) == 0x80) --last;
        text.resize(last);
        if (font->CalcTextSizeA(size, FLT_MAX, 0, (text + "...").c_str()).x <= width) break;
    }
    return text + "...";
}

std::string date(const posts::Post& post) {
    return post.created_at.empty() ? "Date unknown" : post.created_at.substr(0, 10);
}

std::string bytes(long long size) {
    if (size < 1024) return std::to_string(std::max(0LL, size)) + " B";
    if (size < 1024 * 1024) return std::to_string(size / 1024) + " KB";
    return std::to_string(size / (1024 * 1024)) + " MB";
}

} // namespace

void App::openSearch() {
    page_ = Page::Search;
    search_focus_ = true;
}

void App::openCase(const std::string& id) {
    search_ = {};
    selected_case_ = id;
    search_focus_ = false;
    search_open_case_ = true;
    page_ = Page::Search;
}

void App::openCaseAttachment(const posts::Attachment& attachment) {
    // JSON is editable: never let a relative attachment path escape the case
    // storage directory (including via symlinks), or launch executable files.
    std::error_code ec;
    const auto base = std::filesystem::weakly_canonical(app_paths::root() / "data/posts", ec);
    if (ec) {
        showToast("Could not locate the attachment folder.", false);
        return;
    }
    const auto path = std::filesystem::weakly_canonical(
        app_paths::root() / app_paths::fromUtf8(attachment.path), ec);
    const auto relative = path.lexically_relative(base);
    if (ec || relative.empty() || relative.is_absolute() || *relative.begin() == ".." ||
        !std::filesystem::is_regular_file(path, ec) || ec) {
        showToast("Attachment missing or outside the case folder.", false);
        return;
    }
    std::string extension = path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) {
        return static_cast<char>(c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c);
    });
    const std::vector<std::string> documents = {
        ".pdf", ".doc", ".docx", ".txt", ".rtf", ".odt", ".md", ".csv",
        ".xls", ".xlsx", ".ppt", ".pptx", ".png", ".jpg", ".jpeg",
        ".gif", ".bmp", ".webp"};
    const bool document = std::find(documents.begin(), documents.end(), extension) != documents.end();
    const auto target = document ? path : path.parent_path();
    const auto result = reinterpret_cast<std::intptr_t>(
        ShellExecuteW(nullptr, L"open", target.c_str(), nullptr, nullptr, SW_SHOWNORMAL));
    if (result <= 32) showToast("Windows could not open it. Check the default application.", false);
    else if (!document) showToast("Opened the folder; this file type is not launched by the app.", true);
}

void App::drawSearch() {
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    const float s = std::min(display.x / 1280.0f, display.y / 720.0f);
    const float margin = 36.0f * s;
    const float width = display.x - margin * 2;
    const auto& c = theme_.colors;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(ImVec2(0, 0), display, c.background);
    ImFont* body = fonts_.sans_regular ? fonts_.sans_regular : fonts_.sans;

    ImGui::PushFont(body, 16.0f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12 * s, 9 * s));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(12 * s, 10 * s));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20 * s, 18 * s));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 4 * s);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 3 * s);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, c.surface);
    ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(76, 76, 78, 255));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(25, 25, 27, 255));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, IM_COL32(36, 36, 38, 255));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, IM_COL32(42, 42, 44, 255));
    ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(35, 35, 37, 255));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, IM_COL32(58, 58, 60, 255));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, IM_COL32(72, 72, 74, 255));
    ImGui::PushStyleColor(ImGuiCol_Header, IM_COL32(40, 40, 42, 255));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, IM_COL32(33, 33, 35, 255));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, IM_COL32(48, 48, 50, 255));
    ImGui::PushStyleColor(ImGuiCol_Text, c.text);
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, c.text_muted);
    ImGui::PushStyleColor(ImGuiCol_NavCursor, c.border_hover);
    ImGui::PushStyleColor(ImGuiCol_CheckMark, c.text);
    ImGui::PushStyleColor(ImGuiCol_CheckboxSelectedBg, IM_COL32(55, 55, 57, 255));

    bool home = false;
    bool compose = false;
    bool sign_out = false;
    ImGui::SetCursorScreenPos(ImVec2(margin - 8 * s, 23 * s));
    if (ImGui::InvisibleButton("##search_menu", ImVec2(34 * s, 32 * s)))
        ImGui::OpenPopup("##search_account");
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
    draw->AddLine(ImVec2(margin, 76 * s), ImVec2(display.x - margin, 76 * s),
                  IM_COL32(55, 55, 57, 255));

    ImGui::SetCursorScreenPos(ImVec2(display.x - margin - 270 * s, 25 * s));
    home = ImGui::Button("Back to home", ImVec2(134 * s, 34 * s));
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, c.button);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, c.button_hover);
    ImGui::PushStyleColor(ImGuiCol_Text, c.button_text);
    compose = ImGui::Button("+ New case", ImVec2(124 * s, 34 * s));
    ImGui::PopStyleColor(3);

    ImGui::SetNextWindowPos(ImVec2(margin, 60 * s), ImGuiCond_Appearing);
    if (ImGui::BeginPopup("##search_account")) {
        ImGui::TextUnformatted(current_user_.full_name.empty()
                                   ? current_user_.username.c_str() : current_user_.full_name.c_str());
        ImGui::Separator();
        if (ImGui::Selectable("Back to home")) home = true;
        if (ImGui::Selectable("New case")) compose = true;
        if (ImGui::Selectable("Sign out")) sign_out = true;
        ImGui::EndPopup();
    }

    draw->AddText(body, 12 * s, ImVec2(margin, 95 * s), c.text_muted, "THE CASE ARCHIVE");
    draw->AddText(fonts_.serif_big, 39 * s, ImVec2(margin, 111 * s), c.text, "Follow the evidence.");
    const std::string total = std::to_string(posts_.posts().size()) +
        (posts_.posts().size() == 1 ? " case in your local archive" : " cases in your local archive");
    const float total_w = body->CalcTextSizeA(14 * s, FLT_MAX, 0, total.c_str()).x;
    draw->AddText(body, 14 * s, ImVec2(display.x - margin - total_w, 135 * s),
                  c.text_muted, total.c_str());

    ImGui::SetCursorScreenPos(ImVec2(margin, 166 * s));
    ImGui::SetNextItemWidth(width - 178 * s);
    if (search_focus_ || (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_F))) {
        ImGui::SetKeyboardFocusHere();
        search_focus_ = false;
    }
    bool changed = ImGui::InputTextWithHint("##case_query",
        "Search descriptions, tags, case IDs, authors or filenames...", &search_.query);
    ImGui::SameLine();
    if (ImGui::Button("Clear", ImVec2(72 * s, 34 * s))) {
        search_ = {};
        changed = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Refresh", ImVec2(82 * s, 34 * s))) {
        posts::Store refreshed;
        if (refreshed.load(app_paths::file("data/posts.json"))) {
            posts_ = std::move(refreshed);
            changed = true;
            showToast("Case archive refreshed.", true);
        } else {
            showToast("Could not read the archive. Keeping the current cases.", false);
        }
    }

    ImGui::SetCursorScreenPos(ImVec2(margin, 211 * s));
    ImGui::SetNextItemWidth(195 * s);
    const auto available_tags = cases::tags(posts_.posts());
    const std::string tag_preview = search_.tag.empty() ? "All tags" : search_.tag;
    if (ImGui::BeginCombo("##case_tags", tag_preview.c_str())) {
        if (ImGui::Selectable("All tags", search_.tag.empty())) {
            search_.tag.clear();
            changed = true;
        }
        for (const auto& tag : available_tags) {
            ImGui::PushID(tag.c_str());
            if (ImGui::Selectable(tag.c_str(), search_.tag == tag)) {
                search_.tag = tag;
                changed = true;
            }
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    changed |= ImGui::Checkbox("My cases", &search_.mine_only);
    ImGui::SameLine();
    changed |= ImGui::Checkbox("With attachments", &search_.with_attachments);
    ImGui::SameLine(0, 24 * s);
    ImGui::SetNextItemWidth(155 * s);
    int order = search_.oldest_first ? 1 : 0;
    if (ImGui::Combo("##case_sort", &order, "Newest first\0Oldest first\0")) {
        search_.oldest_first = order == 1;
        changed = true;
    }

    const auto& all = posts_.posts();
    const auto matches = cases::search(all, search_, current_user_.username);
    auto selection = std::find_if(matches.begin(), matches.end(), [&](std::size_t i) {
        return all[i].id == selected_case_;
    });
    bool reset_detail = changed || search_open_case_;
    if (selection == matches.end()) {
        selected_case_ = matches.empty() ? "" : all[matches.front()].id;
        reset_detail = true;
    }

    const float top = 264 * s;
    const float panel_h = display.y - top - 26 * s;
    const float list_w = width * 0.385f;
    const float gap = 18 * s;
    ImGui::SetCursorScreenPos(ImVec2(margin, top));
    if (ImGui::BeginChild("##case_results", ImVec2(list_w, panel_h), ImGuiChildFlags_Borders)) {
        ImGui::TextDisabled("%zu %s", matches.size(), matches.size() == 1 ? "CASE FOUND" : "CASES FOUND");
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        if (changed) ImGui::SetScrollY(0);
        if (matches.empty()) {
            ImGui::Spacing();
            ImGui::TextWrapped("%s", all.empty() ? "The archive starts with your first case."
                                               : "No cases match these clues.");
            ImGui::Spacing();
            ImGui::TextDisabled("%s", all.empty() ? "Publish a post to start following the evidence."
                                                  : "Try fewer words or clear the filters.");
            ImGui::Spacing();
            if (ImGui::Button(all.empty() ? "Create a case" : "Clear all filters")) {
                if (all.empty()) compose = true;
                else search_ = {};
            }
        }
        // Fixed-height rows let the clipper keep large archives responsive.
        ImGuiListClipper clipper;
        const float row_h = 112 * s;
        clipper.Begin(static_cast<int>(matches.size()), row_h + ImGui::GetStyle().ItemSpacing.y);
        if (search_open_case_ && selection != matches.end())
            clipper.IncludeItemByIndex(static_cast<int>(std::distance(matches.begin(), selection)));
        while (clipper.Step()) {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                const auto& post = all[matches[static_cast<std::size_t>(row)]];
                ImGui::PushID(post.id.c_str());
                const ImVec2 min = ImGui::GetCursorScreenPos();
                const float row_w = ImGui::GetContentRegionAvail().x;
                const bool selected = selected_case_ == post.id;
                if (ImGui::Selectable("##case_row", selected, 0, ImVec2(row_w, row_h))) {
                    selected_case_ = post.id;
                    reset_detail = true;
                }
                if (search_open_case_ && selected) ImGui::SetScrollHereY(0.5f);
                if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                ImDrawList* list_draw = ImGui::GetWindowDrawList();
                list_draw->PushClipRect(min, min + ImVec2(row_w, row_h), true);
                if (selected)
                    list_draw->AddRectFilled(min, min + ImVec2(2 * s, row_h), c.text);
                const float x = min.x + 12 * s;
                const float text_w = row_w - 24 * s;
                const std::string meta = date(post) + "  /  " + cases::author(post);
                list_draw->AddText(body, 12 * s, ImVec2(x, min.y + 9 * s), c.text_muted,
                                   fit(body, 12 * s, meta, text_w).c_str());
                list_draw->AddText(fonts_.serif_body, 21 * s, ImVec2(x, min.y + 31 * s), c.text,
                                   fit(fonts_.serif_body, 21 * s, cases::title(post), text_w).c_str());
                std::string tags;
                for (const auto& tag : post.tags) tags += (tags.empty() ? "" : "  ") + std::string("#") + tag;
                if (tags.empty()) tags = "No tags";
                list_draw->AddText(body, 13 * s, ImVec2(x, min.y + 64 * s), c.text_muted,
                                   fit(body, 13 * s, tags, text_w).c_str());
                const std::string files = "CASE " + post.id + "  /  " +
                    std::to_string(post.attachments.size()) +
                    (post.attachments.size() == 1 ? " file" : " files");
                list_draw->AddText(body, 11 * s, ImVec2(x, min.y + 88 * s), c.text_muted,
                                   fit(body, 11 * s, files, text_w).c_str());
                list_draw->PopClipRect();
                ImGui::PopID();
            }
        }
    }
    ImGui::EndChild();

    ImGui::SetCursorScreenPos(ImVec2(margin + list_w + gap, top));
    if (ImGui::BeginChild("##case_detail", ImVec2(width - list_w - gap, panel_h),
                          ImGuiChildFlags_Borders)) {
        if (reset_detail) ImGui::SetScrollY(0);
        const auto chosen = std::find_if(matches.begin(), matches.end(), [&](std::size_t i) {
            return all[i].id == selected_case_;
        });
        if (chosen == matches.end()) {
            ImGui::TextDisabled("CASE FILE");
            ImGui::Spacing();
            ImGui::PushFont(fonts_.serif_big, 30 * s);
            ImGui::TextWrapped("Every detail tells a story.");
            ImGui::PopFont();
            ImGui::Spacing();
            ImGui::TextWrapped("Choose a case from the archive to read the full account, "
                               "follow its tags and view the attached evidence.");
            ImGui::Spacing();
            ImGui::TextDisabled("Local archive / No cloud connection required");
        } else {
            const auto& post = all[*chosen];
            ImGui::TextDisabled("CASE FILE  /  %s", post.id.c_str());
            ImGui::Spacing();
            ImGui::PushFont(fonts_.serif_big, 28 * s);
            ImGui::PushTextWrapPos(0);
            ImGui::TextUnformatted(cases::title(post).c_str());
            ImGui::PopTextWrapPos();
            ImGui::PopFont();
            ImGui::Spacing();
            ImGui::TextWrapped("Filed by %s  /  %s (UTC)",
                              cases::author(post).c_str(), date(post).c_str());
            ImGui::Spacing();
            for (std::size_t i = 0; i < post.tags.size(); ++i) {
                const std::string label = "#" + post.tags[i];
                const float tag_w = ImGui::CalcTextSize(label.c_str()).x + 24 * s;
                const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
                if (i > 0 && ImGui::GetItemRectMax().x +
                                 ImGui::GetStyle().ItemSpacing.x + tag_w <= right)
                    ImGui::SameLine();
                ImGui::PushID(static_cast<int>(i));
                if (ImGui::Button(label.c_str())) search_.tag = post.tags[i];
                ImGui::PopID();
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            ImGui::TextDisabled("THE ACCOUNT");
            ImGui::Spacing();
            ImGui::PushTextWrapPos(0);
            ImGui::TextUnformatted(post.description.c_str());
            ImGui::PopTextWrapPos();
            ImGui::Spacing();
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            ImGui::TextDisabled("ATTACHED EVIDENCE  /  %zu", post.attachments.size());
            ImGui::Spacing();
            if (post.attachments.empty()) ImGui::TextDisabled("No files attached to this case.");
            for (std::size_t i = 0; i < post.attachments.size(); ++i) {
                const auto& file = post.attachments[i];
                ImGui::PushID(static_cast<int>(i));
                ImGui::TextWrapped("%s", file.name.c_str());
                ImGui::TextDisabled("%s", bytes(file.size).c_str());
                ImGui::SameLine();
                if (ImGui::SmallButton("Open attachment")) openCaseAttachment(file);
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("Opens documents in your default Windows app.\n"
                                      "Other file types open their folder instead.\n"
                                      "Only open evidence you trust.");
                ImGui::Spacing();
                ImGui::PopID();
            }
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleColor(16);
    ImGui::PopStyleVar(5);
    ImGui::PopFont();
    search_open_case_ = false;

    if (sign_out) {
        releaseTexture(user_avatar_);
        current_user_ = {};
        resetPostDraft();
        search_ = {};
        selected_case_.clear();
        page_ = Page::Login;
        login_.password.clear();
        login_.error.clear();
        showToast("Signed out.", true);
    } else if (compose) {
        openPost();
    } else if (home) {
        page_ = Page::Main;
        main_guard_frames_ = 3;
    }
}
