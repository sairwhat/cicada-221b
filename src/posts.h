#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace posts {

struct Attachment {
    std::string name; // original file name shown in the UI
    std::string path; // path relative to the project root
    long long size = 0;
};

struct Post {
    std::string id;
    std::string author_username;
    std::string author_name;
    bool anonymous = false;
    std::string description;
    std::vector<std::string> tags;
    std::vector<Attachment> attachments;
    std::string created_at;
};

class Store {
public:
    bool load(const std::filesystem::path& path);
    bool add(const Post& post);
    int countFor(const std::string& username) const;

    const std::vector<Post>& posts() const { return posts_; }
    const std::filesystem::path& path() const { return path_; }

private:
    bool save() const;

    std::filesystem::path path_;
    std::vector<Post> posts_;
};

std::string isoNow();
std::string safeFileName(const std::string& name);
std::string displayName(const std::string& path);

} // namespace posts
