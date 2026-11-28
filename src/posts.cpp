#include "posts.h"

#include <algorithm>
#include <cctype>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>

#include "json.hpp"

namespace posts {

namespace {

using json = nlohmann::json;

json _toJson(const Post& post) {
    json item;
    item["id"] = post.id;
    item["author_username"] = post.author_username;
    item["author_name"] = post.author_name;
    item["anonymous"] = post.anonymous;
    item["description"] = post.description;
    item["tags"] = post.tags;
    item["attachments"] = json::array();
    for (const Attachment& attachment : post.attachments) {
        json file;
        file["name"] = attachment.name;
        file["path"] = attachment.path;
        file["size"] = attachment.size;
        item["attachments"].push_back(std::move(file));
    }
    item["created_at"] = post.created_at;
    return item;
}

std::string pathToUtf8(const std::filesystem::path& path) {
    const std::u8string value = path.u8string();
    return std::string(value.begin(), value.end());
}

Post _fromJson(const json& item) {
    Post post;
    if (item.contains("id") && item.at("id").is_string()) {
        post.id = item.at("id").get<std::string>();
    }
    if (item.contains("author_username") && item.at("author_username").is_string()) {
        post.author_username = item.at("author_username").get<std::string>();
    }
    if (item.contains("author_name") && item.at("author_name").is_string()) {
        post.author_name = item.at("author_name").get<std::string>();
    }
    if (item.contains("anonymous") && item.at("anonymous").is_boolean()) {
        post.anonymous = item.at("anonymous").get<bool>();
    }
    if (item.contains("description") && item.at("description").is_string()) {
        post.description = item.at("description").get<std::string>();
    }
    if (item.contains("created_at") && item.at("created_at").is_string()) {
        post.created_at = item.at("created_at").get<std::string>();
    }
    if (item.contains("tags") && item.at("tags").is_array()) {
        for (const json& tag : item.at("tags")) {
            if (tag.is_string()) {
                post.tags.push_back(tag.get<std::string>());
            }
        }
    }
    if (item.contains("attachments") && item.at("attachments").is_array()) {
        for (const json& entry : item.at("attachments")) {
            if (!entry.is_object()) {
                continue;
            }
            Attachment attachment;
            if (entry.contains("name") && entry.at("name").is_string()) {
                attachment.name = entry.at("name").get<std::string>();
            }
            if (entry.contains("path") && entry.at("path").is_string()) {
                attachment.path = entry.at("path").get<std::string>();
            }
            if (entry.contains("size") && entry.at("size").is_number_integer()) {
                attachment.size = entry.at("size").get<long long>();
            }
            if (!attachment.path.empty()) {
                post.attachments.push_back(std::move(attachment));
            }
        }
    }
    return post;
}

} // namespace

bool Store::load(const std::filesystem::path& path) {
    path_ = path;
    posts_.clear();

    std::error_code ec;
    std::filesystem::create_directories(path_.parent_path(), ec);

    if (!std::filesystem::exists(path_)) {
        return save();
    }

    try {
        std::ifstream input(path_);
        if (!input.is_open()) {
            return false;
        }
        json root;
        input >> root;
        if (root.contains("posts") && root.at("posts").is_array()) {
            for (const json& item : root.at("posts")) {
                if (item.is_object()) {
                    Post post = _fromJson(item);
                    if (!post.id.empty()) {
                        posts_.push_back(std::move(post));
                    }
                }
            }
        }
    } catch (...) {
        return false;
    }
    return true;
}

bool Store::add(const Post& post) {
    posts_.push_back(post);
    if (!save()) {
        posts_.pop_back();
        return false;
    }
    return true;
}

int Store::countFor(const std::string& username) const {
    const std::string needle = username;
    return static_cast<int>(std::count_if(posts_.begin(), posts_.end(), [&](const Post& post) {
        return post.author_username == needle;
    }));
}

bool Store::save() const {
    try {
        std::error_code ec;
        std::filesystem::create_directories(path_.parent_path(), ec);
        const std::filesystem::path temporary = path_.parent_path() / "posts.json.tmp";
        {
            std::ofstream output(temporary, std::ios::trunc);
            if (!output.is_open()) {
                return false;
            }
            json root;
            root["schema"] = 1;
            root["posts"] = json::array();
            for (const Post& post : posts_) {
                root["posts"].push_back(_toJson(post));
            }
            output << std::setw(2) << root << '\n';
            if (!output.good()) {
                return false;
            }
        }
        std::filesystem::remove(path_, ec);
        std::filesystem::rename(temporary, path_, ec);
        return !ec;
    } catch (...) {
        return false;
    }
}

std::string isoNow() {
    const std::time_t now = std::time(nullptr);
    std::tm tm{};
    if (const std::tm* utc = std::gmtime(&now)) {
        tm = *utc;
    }
    std::ostringstream out;
    out << std::put_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
    return out.str();
}

std::string safeFileName(const std::string& name) {
    std::string value = pathToUtf8(std::filesystem::path(name).filename());
    for (char& c : value) {
        const unsigned char uc = static_cast<unsigned char>(c);
        if (uc < 32 || std::string("<>:\"/\\|?*").find(c) != std::string::npos) {
            c = '_';
        }
    }
    while (!value.empty() && (value.back() == '.' || value.back() == ' ')) {
        value.pop_back();
    }
    if (value.empty()) {
        value = "attachment";
    }
    if (value.size() > 120) {
        const std::filesystem::path path(value);
        std::string extension = path.extension().string();
        if (extension.size() > 12) {
            extension.clear();
        }
        value = value.substr(0, 120 - extension.size()) + extension;
    }
    return value;
}

std::string displayName(const std::string& path) {
    return pathToUtf8(std::filesystem::path(path).filename());
}

} // namespace posts
