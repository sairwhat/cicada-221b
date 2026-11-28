#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace auth {

std::string trim(const std::string& value);
std::string lower(const std::string& value);
bool validEmail(const std::string& value);
bool validUsername(const std::string& value);
bool strongPassword(const std::string& value);

std::string sha256Hex(const std::string& value);
std::string randomHex(std::size_t bytes);

struct User {
    std::string id;
    std::string full_name;
    std::string email;
    std::string username;
    std::string password_salt;
    std::string password_hash;
    std::string date_of_birth;
    bool is_official = false;
    std::string badge_number;
    std::string access_code = "N/A";
    std::string avatar_path;
    std::string created_at;
};

struct RegisterInput {
    std::string full_name;
    std::string email;
    std::string username;
    std::string password;
    std::string date_of_birth;
    bool is_official = false;
    std::string badge_number;
    std::string access_code;
    std::string avatar_path;
};

struct AuthResult {
    bool ok = false;
    std::string message;
    std::string field;
};

class Store {
public:
    bool load(const std::filesystem::path& path);

    AuthResult signUp(const RegisterInput& input, User& out_user);
    AuthResult signIn(const std::string& identifier, const std::string& password, User& out_user) const;

    const std::vector<User>& users() const { return users_; }
    const std::filesystem::path& path() const { return path_; }

private:
    bool save() const;
    bool emailExists(const std::string& email) const;
    bool usernameExists(const std::string& username) const;

    std::filesystem::path path_;
    std::vector<User> users_;
};

} // namespace auth
