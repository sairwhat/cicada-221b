#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "assets.h"
#include "auth.h"
#include "case_search.h"
#include "imgui.h"
#include "posts.h"
#include "theme.h"

struct ID3D11Device;
struct ID3D11DeviceContext;

class App {
public:
    bool initialize(ID3D11Device* device, ID3D11DeviceContext* context, float ui_scale,
                    Theme theme, const std::string& start_page);
    void shutdown();
    void frame();

private:
    enum class Page { Login, Register, Main, Post, Search, About, Latest };
    enum class SectionAction { None, Home, Search, Post, About, Latest, SignOut };

    struct LoginForm {
        std::string email;
        std::string password;
        std::string error;
    };

    struct RegisterForm {
        std::string full_name;
        std::string email;
        std::string confirm_email;
        int dob_year = 2000;
        int dob_month = 1;
        int dob_day = 1;
        bool dob_set = false;
        bool official = false;
        bool official_chosen = false;
        std::string badge_number;
        std::string access_code;
        std::string username;
        std::string password;
        std::string confirm_password;
        std::string avatar_source;
        std::string error;
        std::unordered_map<std::string, std::string> errors;

        std::string dateString() const;
    };

    struct PostDraft {
        std::string description;
        std::string tag_input;
        std::vector<std::string> tags = {"Urgent", "Politics", "Murder",
                                         "Fraud",  "Rumor",    "Robbery"};
        std::vector<std::string> attachments; // source paths for the files to copy
        bool anonymous = false;
        std::string error;
    };

    void drawLogin();
    void drawRegister();
    void drawMain();
    void drawPost();
    void drawSearch();
    void openSearch();
    void openCaseAttachment(const posts::Attachment& attachment);
    void drawAbout();
    void drawLatest();
    SectionAction drawSectionHeader(const char* section);
    void navigateSection(SectionAction action);
    void openCase(const std::string& id);

    void submitLogin();
    void submitRegister();
    void submitPost();
    void openRegister();
    void openLogin();
    void openPost();
    void resetRegister();
    void resetPostDraft();
    void addPostTag(const std::string& tag);
    void attachPostFiles();
    void showToast(const std::string& message, bool success);
    void drawToast();

    std::string fieldError(const char* field) const;

    ID3D11Device* device_ = nullptr;
    ID3D11DeviceContext* context_ = nullptr;

    Theme theme_;
    Fonts fonts_;
    float ui_scale_ = 1.0f;
    float time_ = 0.0f;
    bool first_frame_ = true;

    Page page_ = Page::Login;
    int main_guard_frames_ = 0;
    int post_guard_frames_ = 0;
    auth::Store auth_;
    auth::User current_user_;
    posts::Store posts_;

    LoginForm login_;
    RegisterForm register_;
    PostDraft post_;
    cases::Filter search_;
    std::string selected_case_;
    bool search_focus_ = false;
    bool search_open_case_ = false;
    bool latest_attachments_only_ = false;

    Texture logo_;
    Texture icon_user_;
    Texture icon_lock_;
    Texture register_avatar_;
    Texture user_avatar_;
    Texture art_post_;
    Texture art_search_;
    Texture art_about_;
    Texture art_latest_;

    std::string toast_message_;
    bool toast_success_ = true;
    float toast_timer_ = 0.0f;
};
