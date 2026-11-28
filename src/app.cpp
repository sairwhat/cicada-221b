#include "app.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>

#include "globe.h"
#include "widgets.h"

std::string App::RegisterForm::dateString() const {
    if (!dob_set) {
        return {};
    }
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d", dob_year, dob_month, dob_day);
    return buffer;
}

bool App::initialize(ID3D11Device* device, ID3D11DeviceContext* context, float ui_scale,
                     Theme theme, const std::string& start_page) {
    device_ = device;
    context_ = context;
    theme_ = std::move(theme);
    ui_scale_ = std::max(0.5f, ui_scale);

    applyThemeStyle(theme_, ui_scale_);
    loadFonts(fonts_, theme_, ui_scale_);

    logo_ = loadTexture(device_, app_paths::file("assets/logo-wordmark.png"));
    icon_user_ = loadTexture(device_, app_paths::file("assets/User-TwoTone-32px.png"));
    icon_lock_ = loadTexture(device_, app_paths::file("assets/Lock1-TwoTone-32px.png"));

    // Card artwork ships as animated GIFs; the main panel uses their first frame.
    art_post_ = loadTexture(device_, app_paths::file("assets/download (1).gif"));
    art_search_ = loadTexture(device_, app_paths::file("assets/Found on Cosmos.gif"));
    art_about_ = loadTexture(device_, app_paths::file("assets/download.gif"));
    art_latest_ = loadTexture(device_, app_paths::file("assets/SIGH.gif"));

    const bool loaded = auth_.load(app_paths::file("data/users.json"));
    if (!loaded) {
        showToast("Could not read data/users.json. Starting with an empty vault.", false);
    }
    posts_.load(app_paths::file("data/posts.json"));

    if (start_page == "register" || start_page == "signup") {
        page_ = Page::Register;
    } else if (start_page == "home") {
        page_ = Page::Login;
    } else {
        page_ = Page::Login;
    }

    return true;
}

void App::shutdown() {
    releaseTexture(logo_);
    releaseTexture(icon_user_);
    releaseTexture(icon_lock_);
    releaseTexture(register_avatar_);
    releaseTexture(user_avatar_);
    releaseTexture(art_post_);
    releaseTexture(art_search_);
    releaseTexture(art_about_);
    releaseTexture(art_latest_);
}

void App::frame() {
    const ImGuiIO& io = ImGui::GetIO();
    const float delta = std::min(io.DeltaTime, 0.1f);
    time_ += delta;
    if (first_frame_) {
        // ImGui highlights the first item as soon as the context is created; the
        // reference designs show no focus ring until the user actually navigates.
        ImGui::SetNavCursorVisible(false);
        first_frame_ = false;
    }
    if (toast_timer_ > 0.0f) {
        toast_timer_ = std::max(0.0f, toast_timer_ - delta);
    }

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("##cicada_root", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus |
                     ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_NoBackground |
                     ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    switch (page_) {
        case Page::Login:
            drawLogin();
            break;
        case Page::Register:
            drawRegister();
            break;
        case Page::Main:
            drawMain();
            break;
        case Page::Post:
            drawPost();
            break;
        case Page::Search:
            drawSearch();
            break;
        case Page::About:
            drawAbout();
            break;
        case Page::Latest:
            drawLatest();
            break;
    }

    const bool popup_open = ImGui::IsPopupOpen(
        "", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
    if (page_ == Page::Register && ImGui::IsKeyPressed(ImGuiKey_Escape) &&
        !popup_open && !ImGui::IsAnyItemActive()) {
        openLogin();
    }

    drawToast();
    ImGui::End();
    ImGui::PopStyleVar();
}

void App::submitLogin() {
    login_.error.clear();
    const std::string identifier = auth::trim(login_.email);
    if (identifier.empty() || login_.password.empty()) {
        login_.error = "Enter your email and password.";
        return;
    }

    auth::User user;
    const auth::AuthResult result = auth_.signIn(identifier, login_.password, user);
    if (!result.ok) {
        login_.error = result.message;
        return;
    }

    current_user_ = user;
    latest_attachments_only_ = false;
    search_open_case_ = false;
    login_.password.clear();
    login_.error.clear();
    releaseTexture(user_avatar_);
    if (!current_user_.avatar_path.empty()) {
        std::filesystem::path avatar = app_paths::fromUtf8(current_user_.avatar_path);
        if (avatar.is_relative()) {
            avatar = app_paths::root() / avatar;
        }
        user_avatar_ = loadTexture(device_, avatar);
    }
    page_ = Page::Main;
    main_guard_frames_ = 3;
    showToast("Welcome back, " + current_user_.full_name + ".", true);
}

void App::submitRegister() {
    register_.errors.clear();
    register_.error.clear();

    auto fail = [&](const char* field, const std::string& message) {
        if (register_.errors.find(field) == register_.errors.end()) {
            register_.errors[field] = message;
            if (register_.error.empty()) {
                register_.error = message;
            }
        }
    };

    const std::string full_name = auth::trim(register_.full_name);
    const std::string email = auth::trim(register_.email);
    const std::string confirm_email = auth::trim(register_.confirm_email);
    const std::string username = auth::trim(register_.username);

    if (full_name.size() < 2) {
        fail("full_name", "Enter your full name.");
    }
    if (!auth::validEmail(email)) {
        fail("email", "Enter a valid email address.");
    } else if (auth::lower(email) != auth::lower(confirm_email)) {
        fail("confirm_email", "Email addresses do not match.");
    }
    if (!register_.dob_set) {
        fail("dob", "Select your date of birth.");
    }
    if (!register_.official_chosen) {
        fail("official", "Select whether you are an official.");
    } else if (register_.official && auth::trim(register_.badge_number).empty()) {
        fail("badge", "Enter your badge number.");
    }
    if (!auth::validUsername(username)) {
        fail("username", "Use 3-20 letters, numbers, or underscores.");
    }
    if (!auth::strongPassword(register_.password)) {
        fail("password", "Use 8+ characters with a letter and a number.");
    } else if (register_.password != register_.confirm_password) {
        fail("confirm_password", "Passwords do not match.");
    }

    if (!register_.error.empty()) {
        return;
    }

    auth::RegisterInput input;
    input.full_name = full_name;
    input.email = email;
    input.username = username;
    input.password = register_.password;
    input.date_of_birth = register_.dateString();
    input.is_official = register_.official;
    input.badge_number = auth::trim(register_.badge_number);
    input.access_code = auth::trim(register_.access_code);
    input.avatar_path = {};

    if (!register_.avatar_source.empty()) {
        std::error_code ec;
        const std::filesystem::path source = app_paths::fromUtf8(register_.avatar_source);
        std::filesystem::path directory = app_paths::file("data/avatars");
        std::filesystem::create_directories(directory, ec);
        std::string extension = source.extension().string();
        if (extension.empty()) {
            extension = ".png";
        }
        const std::filesystem::path destination =
            directory / (auth::lower(username) + extension);
        std::filesystem::copy_file(source, destination,
                                   std::filesystem::copy_options::overwrite_existing, ec);
        if (!ec) {
            const std::filesystem::path relative =
                std::filesystem::relative(destination, app_paths::root(), ec);
            input.avatar_path = ec ? destination.string() : relative.generic_string();
        }
    }

    auth::User user;
    const auth::AuthResult result = auth_.signUp(input, user);
    if (!result.ok) {
        if (!result.field.empty()) {
            register_.errors[result.field] = result.message;
        }
        register_.error = result.message;
        return;
    }

    login_.email = user.email;
    login_.password.clear();
    login_.error.clear();
    showToast("Account created. Sign in to continue.", true);
    resetRegister();
    page_ = Page::Login;
}

void App::openRegister() {
    page_ = Page::Register;
    register_.error.clear();
    register_.errors.clear();
}

void App::openLogin() {
    page_ = Page::Login;
    login_.error.clear();
}

void App::openPost() {
    page_ = Page::Post;
    post_guard_frames_ = 3;
    post_.error.clear();
}

void App::resetPostDraft() {
    post_ = PostDraft{};
}

void App::addPostTag(const std::string& tag) {
    std::string value = auth::trim(tag);
    if (value.empty()) {
        return;
    }
    if (value.size() > 24) {
        value.resize(24);
        value = auth::trim(value);
    }
    if (post_.tags.size() >= 8) {
        showToast("Up to 8 tags per post.", false);
        return;
    }
    const std::string needle = auth::lower(value);
    for (const std::string& existing : post_.tags) {
        if (auth::lower(existing) == needle) {
            return;
        }
    }
    post_.tags.push_back(value);
}

void App::attachPostFiles() {
    if (post_.attachments.size() >= 8) {
        showToast("Up to 8 files per post.", false);
        return;
    }

    const std::vector<std::string> picked = pickDocumentFiles();
    bool limited = false;
    for (const std::string& path : picked) {
        if (post_.attachments.size() >= 8) {
            limited = true;
            break;
        }
        if (std::find(post_.attachments.begin(), post_.attachments.end(), path) !=
            post_.attachments.end()) {
            continue;
        }
        post_.attachments.push_back(path);
    }
    if (limited) {
        showToast("Up to 8 files per post.", false);
    }
}

void App::submitPost() {
    post_.error.clear();
    const std::string description = auth::trim(post_.description);
    if (description.empty()) {
        post_.error = "Write a description before uploading.";
        showToast(post_.error, false);
        return;
    }
    if (post_.attachments.size() > 8) {
        post_.error = "Up to 8 files per post.";
        showToast(post_.error, false);
        return;
    }

    const std::string id = auth::randomHex(8);
    const std::filesystem::path folder =
        app_paths::root() / "data" / "posts" / app_paths::fromUtf8(id);

    std::error_code ec;
    std::filesystem::create_directories(folder, ec);
    if (ec) {
        post_.error = "Could not create the post folder.";
        showToast(post_.error, false);
        return;
    }

    posts::Post post;
    post.id = id;
    post.author_username = current_user_.username;
    post.author_name = current_user_.full_name;
    post.anonymous = post_.anonymous;
    post.description = description;
    post.tags = post_.tags;
    post.created_at = posts::isoNow();

    std::vector<std::string> used_names;
    for (const std::string& source_value : post_.attachments) {
        const std::filesystem::path source = app_paths::fromUtf8(source_value);
        if (!std::filesystem::exists(source, ec) || ec) {
            post_.error = "One of the selected files no longer exists.";
            std::filesystem::remove_all(folder, ec);
            showToast(post_.error, false);
            return;
        }

        std::string name = posts::safeFileName(posts::displayName(source_value));
        const std::filesystem::path name_path(name);
        const std::string stem = name_path.stem().string();
        const std::string extension = name_path.extension().string();
        int suffix = 2;
        while (std::find(used_names.begin(), used_names.end(), name) != used_names.end()) {
            name = stem + "_" + std::to_string(suffix++) + extension;
        }
        used_names.push_back(name);

        const std::filesystem::path destination = folder / app_paths::fromUtf8(name);
        std::filesystem::copy_file(source, destination,
                                   std::filesystem::copy_options::overwrite_existing, ec);
        if (ec) {
            post_.error = "Could not copy " + name + " into the post.";
            std::filesystem::remove_all(folder, ec);
            showToast(post_.error, false);
            return;
        }

        posts::Attachment attachment;
        attachment.name = posts::displayName(source_value);
        attachment.path = "data/posts/" + id + "/" + name;
        attachment.size = static_cast<long long>(std::filesystem::file_size(destination, ec));
        if (ec) {
            attachment.size = 0;
        }
        post.attachments.push_back(std::move(attachment));
    }

    if (!posts_.add(post)) {
        std::filesystem::remove_all(folder, ec);
        post_.error = "Could not save your post. Check data/posts.json permissions.";
        showToast(post_.error, false);
        return;
    }

    resetPostDraft();
    page_ = Page::Main;
    main_guard_frames_ = 3;
    showToast("Your post is live.", true);
}

void App::resetRegister() {
    releaseTexture(register_avatar_);
    register_ = RegisterForm{};
}

void App::showToast(const std::string& message, bool success) {
    toast_message_ = message;
    toast_success_ = success;
    toast_timer_ = 3.4f;
}

void App::drawToast() {
    if (toast_timer_ <= 0.0f || toast_message_.empty()) {
        return;
    }

    const float s = ui_scale_;
    const float fade = std::min(1.0f, std::min(toast_timer_ / 0.35f, 1.0f));
    const int alpha = static_cast<int>(fade * 255.0f);

    ImFont* font = fonts_.sans_small;
    const ImVec2 text_size = ui::measure(font, toast_message_);
    const float padding_x = 18.0f * s;
    const float height = 38.0f * s;
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    const float width = text_size.x + padding_x * 2.0f + 14.0f * s;
    const ImVec2 min((display.x - width) * 0.5f, display.y - 56.0f * s);
    const ImVec2 max(min.x + width, min.y + height);

    ImDrawList* draw_list = ImGui::GetForegroundDrawList();
    const ImU32 accent = toast_success_ ? theme_.colors.success : theme_.colors.error;
    draw_list->AddRectFilled(min, max, IM_COL32(14, 14, 14, alpha), 19.0f * s);
    draw_list->AddRect(min, max, (accent & ~IM_COL32_A_MASK) | (static_cast<ImU32>(alpha) << 24),
                       19.0f * s, 0, 1.0f * s);

    const ImVec2 dot_center(min.x + padding_x * 0.72f, (min.y + max.y) * 0.5f);
    draw_list->AddCircleFilled(dot_center, 4.0f * s,
                               (accent & ~IM_COL32_A_MASK) | (static_cast<ImU32>(alpha) << 24));
    draw_list->AddText(font, font->LegacySize,
                       ImVec2(dot_center.x + 8.0f * s, min.y + (height - font->LegacySize) * 0.5f),
                       (theme_.colors.text & ~IM_COL32_A_MASK) |
                           (static_cast<ImU32>(alpha) << IM_COL32_A_SHIFT),
                       toast_message_.c_str());
}

std::string App::fieldError(const char* field) const {
    const auto it = register_.errors.find(field);
    return it == register_.errors.end() ? std::string{} : it->second;
}
