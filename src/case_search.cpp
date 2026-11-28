#include "case_search.h"

#include <algorithm>
#include <sstream>

namespace cases {
namespace {

std::string lower(std::string value) {
    for (char& c : value) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return value;
}

} // namespace

std::string author(const posts::Post& post) {
    if (post.anonymous) return "Anonymous";
    return post.author_name.empty() ? post.author_username : post.author_name;
}

std::string title(const posts::Post& post) {
    const std::size_t start = post.description.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "Untitled case";
    std::size_t end = post.description.find_first_of("\r\n", start);
    if (end == std::string::npos) end = post.description.size();
    // Keep UTF-8 characters whole when shortening a long opening line.
    if (end - start > 100) {
        end = start + 100;
        while (end > start &&
               (static_cast<unsigned char>(post.description[end]) & 0xc0) == 0x80) --end;
        return post.description.substr(start, end - start) + "...";
    }
    return post.description.substr(start, end - start);
}

std::vector<std::string> tags(const std::vector<posts::Post>& posts) {
    std::vector<std::string> result;
    for (const auto& post : posts) {
        for (const auto& tag : post.tags) {
            if (tag.empty()) continue;
            if (std::none_of(result.begin(), result.end(), [&](const auto& existing) {
                    return lower(existing) == lower(tag);
                })) result.push_back(tag);
        }
    }
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) {
        return lower(a) < lower(b);
    });
    return result;
}

std::vector<std::size_t> search(const std::vector<posts::Post>& posts,
                              const Filter& filter, const std::string& viewer) {
    std::istringstream input(lower(filter.query));
    std::vector<std::string> words;
    for (std::string word; input >> word;) words.push_back(std::move(word));

    std::vector<std::size_t> result;
    for (std::size_t i = 0; i < posts.size(); ++i) {
        const auto& post = posts[i];
        if (filter.mine_only && post.author_username != viewer) continue;
        if (filter.with_attachments && post.attachments.empty()) continue;
        if (!filter.tag.empty() &&
            std::none_of(post.tags.begin(), post.tags.end(), [&](const auto& tag) {
                return lower(tag) == lower(filter.tag);
            })) continue;

        std::string text = post.id + "\n" + post.description + "\n" + post.created_at +
                           "\n" + author(post);
        if (!post.anonymous) text += "\n" + post.author_username;
        for (const auto& tag : post.tags) text += "\n" + tag;
        for (const auto& file : post.attachments) text += "\n" + file.name;
        text = lower(std::move(text));
        if (std::all_of(words.begin(), words.end(), [&](const auto& word) {
                return text.find(word) != std::string::npos;
            })) result.push_back(i);
    }
    std::sort(result.begin(), result.end(), [&](std::size_t a, std::size_t b) {
        if (posts[a].created_at != posts[b].created_at) {
            return filter.oldest_first ? posts[a].created_at < posts[b].created_at
                                       : posts[a].created_at > posts[b].created_at;
        }
        return posts[a].id < posts[b].id;
    });
    return result;
}

} // namespace cases
