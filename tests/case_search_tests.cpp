#include "case_search.h"

#include <cstdlib>
#include <iostream>

namespace {
void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}
} // namespace

int main() {
    posts::Post first;
    first.id = "case-a";
    first.description = "The missing envelope\nFound near Baker Street.";
    first.author_name = "Sherlock Holmes";
    first.author_username = "sherlock";
    first.tags = {"Urgent", "Fraud"};
    first.created_at = "2026-01-01T10:00:00Z";
    first.attachments = {{"Lab Report.pdf", "data/posts/case-a/report.pdf", 100}};
    posts::Post second;
    second.id = "case-b";
    second.description = "A stolen painting";
    second.author_name = "Secret Person";
    second.author_username = "hidden_user";
    second.anonymous = true;
    second.tags = {"urgent", "Robbery"};
    second.created_at = "2026-02-01T10:00:00Z";
    const std::vector<posts::Post> posts = {first, second};
    cases::Filter filter;
    check(cases::search({}, filter, "sherlock").empty(), "empty archive");
    check(cases::search(posts, filter, "sherlock") == std::vector<std::size_t>({1, 0}), "newest first");
    filter.oldest_first = true;
    check(cases::search(posts, filter, "sherlock") == std::vector<std::size_t>({0, 1}), "oldest first");
    filter.query = "  ENVELOPE   urgent  report.PDF ";
    check(cases::search(posts, filter, "") == std::vector<std::size_t>({0}), "all words, across fields");
    filter.query = "Sherlock";
    check(cases::search(posts, filter, "").size() == 1, "public author");
    filter.query = "hidden_user";
    check(cases::search(posts, filter, "").empty(), "anonymous username hidden");
    filter.query = "Secret Person";
    check(cases::search(posts, filter, "").empty(), "anonymous full name hidden");
    filter.query = "Anonymous";
    check(cases::search(posts, filter, "") == std::vector<std::size_t>({1}), "anonymous label searchable");
    filter.query = "case-b";
    check(cases::search(posts, filter, "") == std::vector<std::size_t>({1}), "case ID");
    filter.query = "";
    filter.tag = "FRAUD";
    check(cases::search(posts, filter, "").size() == 1, "case insensitive tag");
    filter.tag = "";
    filter.with_attachments = true;
    check(cases::search(posts, filter, "") == std::vector<std::size_t>({0}), "attachment filter");
    filter.with_attachments = false;
    filter.mine_only = true;
    check(cases::search(posts, filter, "hidden_user") == std::vector<std::size_t>({1}),
          "my cases includes own anonymous cases");
    check(cases::search(posts, filter, "nobody").empty(), "my cases excludes others");
    filter.with_attachments = true;
    check(cases::search(posts, filter, "hidden_user").empty(), "combined filters");
    check(cases::tags(posts) == std::vector<std::string>({"Fraud", "Robbery", "Urgent"}),
          "sorted deduplicated tags");
    check(cases::title(first) == "The missing envelope", "title from opening line");
    check(cases::author(second) == "Anonymous", "anonymous display");
    check(cases::title({}) == "Untitled case", "empty title fallback");
    posts::Post long_post;
    long_post.description = std::string(99, 'a') + "\xE2\x80\x94" + "end";
    check(cases::title(long_post) == std::string(99, 'a') + "...", "UTF-8 truncation");
    first.author_name.clear();
    check(cases::author(first) == "sherlock", "public username fallback");
    first.created_at = second.created_at;
    filter = {};
    check(cases::search({second, first}, filter, "") == std::vector<std::size_t>({1, 0}),
          "stable ID ordering for equal dates");
    filter.query = "not-a-real-clue";
    check(cases::search(posts, filter, "").empty(), "no matches");
    filter.query = "2026-01";
    check(cases::search(posts, filter, "") == std::vector<std::size_t>({0}), "date search");
    std::cout << "All case search tests passed.\n";
}
