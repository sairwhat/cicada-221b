#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "posts.h"

namespace cases {

struct Filter {
    std::string query;
    std::string tag;
    bool mine_only = false;
    bool with_attachments = false;
    bool oldest_first = false;
};

// Indices into the store, ordered by creation time. Every query word must match
// a public field. Anonymous author identities are never included in the index.
std::vector<std::size_t> search(const std::vector<posts::Post>& posts,
                              const Filter& filter, const std::string& viewer);
std::vector<std::string> tags(const std::vector<posts::Post>& posts);
std::string title(const posts::Post& post);
std::string author(const posts::Post& post);

} // namespace cases
