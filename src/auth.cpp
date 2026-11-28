#include "auth.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <random>
#include <sstream>

#include "json.hpp"

namespace auth {

namespace {

using json = nlohmann::json;

constexpr std::uint32_t kRound[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u};

inline std::uint32_t rotr(std::uint32_t value, int bits) {
    return (value >> bits) | (value << (32 - bits));
}

class Sha256 {
public:
    Sha256() {
        state_ = {0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
                  0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};
    }

    void update(const unsigned char* data, std::size_t length) {
        total_ += length;
        while (length > 0) {
            const std::size_t take = std::min(length, sizeof(buffer_) - buffer_size_);
            std::copy(data, data + take, buffer_ + buffer_size_);
            buffer_size_ += take;
            data += take;
            length -= take;
            if (buffer_size_ == sizeof(buffer_)) {
                transform(buffer_);
                buffer_size_ = 0;
            }
        }
    }

    std::string finalHex() {
        const std::uint64_t bit_count = total_ * 8ull;
        const unsigned char one = 0x80;
        update(&one, 1);
        const unsigned char zero = 0x00;
        while (buffer_size_ != 56) {
            update(&zero, 1);
        }
        unsigned char length_bytes[8] = {};
        for (int i = 0; i < 8; ++i) {
            length_bytes[7 - i] = static_cast<unsigned char>((bit_count >> (i * 8)) & 0xFFu);
        }
        update(length_bytes, sizeof(length_bytes));

        std::ostringstream out;
        out << std::hex << std::setfill('0');
        for (std::uint32_t word : state_) {
            out << std::setw(8) << word;
        }
        return out.str();
    }

private:
    void transform(const unsigned char* chunk) {
        std::uint32_t w[64] = {};
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<std::uint32_t>(chunk[i * 4]) << 24) |
                   (static_cast<std::uint32_t>(chunk[i * 4 + 1]) << 16) |
                   (static_cast<std::uint32_t>(chunk[i * 4 + 2]) << 8) |
                   static_cast<std::uint32_t>(chunk[i * 4 + 3]);
        }
        for (int i = 16; i < 64; ++i) {
            const std::uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            const std::uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }

        std::uint32_t a = state_[0];
        std::uint32_t b = state_[1];
        std::uint32_t c = state_[2];
        std::uint32_t d = state_[3];
        std::uint32_t e = state_[4];
        std::uint32_t f = state_[5];
        std::uint32_t g = state_[6];
        std::uint32_t h = state_[7];

        for (int i = 0; i < 64; ++i) {
            const std::uint32_t s1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            const std::uint32_t ch = (e & f) ^ ((~e) & g);
            const std::uint32_t temp1 = h + s1 + ch + kRound[i] + w[i];
            const std::uint32_t s0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            const std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            const std::uint32_t temp2 = s0 + maj;

            h = g;
            g = f;
            f = e;
            e = d + temp1;
            d = c;
            c = b;
            b = a;
            a = temp1 + temp2;
        }

        state_[0] += a;
        state_[1] += b;
        state_[2] += c;
        state_[3] += d;
        state_[4] += e;
        state_[5] += f;
        state_[6] += g;
        state_[7] += h;
    }

    std::array<std::uint32_t, 8> state_{};
    unsigned char buffer_[64] = {};
    std::size_t buffer_size_ = 0;
    std::uint64_t total_ = 0;
};

std::mt19937_64& rng() {
    static std::mt19937_64 generator([] {
        std::random_device device;
        std::seed_seq seed{device(), device(), device(), device(),
                           static_cast<unsigned>(std::chrono::high_resolution_clock::now().time_since_epoch().count())};
        return std::mt19937_64(seed);
    }());
    return generator;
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

json toJson(const User& user) {
    return json{{"id", user.id},
                {"full_name", user.full_name},
                {"email", user.email},
                {"username", user.username},
                {"password_salt", user.password_salt},
                {"password_hash", user.password_hash},
                {"date_of_birth", user.date_of_birth},
                {"is_official", user.is_official},
                {"badge_number", user.badge_number},
                {"access_code", user.access_code},
                {"avatar_path", user.avatar_path},
                {"created_at", user.created_at}};
}

User fromJson(const json& value) {
    User user;
    auto read = [&](const char* key, std::string& target) {
        if (value.contains(key) && value.at(key).is_string()) {
            target = value.at(key).get<std::string>();
        }
    };
    read("id", user.id);
    read("full_name", user.full_name);
    read("email", user.email);
    read("username", user.username);
    read("password_salt", user.password_salt);
    read("password_hash", user.password_hash);
    read("date_of_birth", user.date_of_birth);
    read("badge_number", user.badge_number);
    read("access_code", user.access_code);
    read("avatar_path", user.avatar_path);
    read("created_at", user.created_at);
    if (value.contains("is_official") && value.at("is_official").is_boolean()) {
        user.is_official = value.at("is_official").get<bool>();
    }
    return user;
}

} // namespace

std::string trim(const std::string& value) {
    std::size_t begin = 0;
    while (begin < value.size() && std::isspace(static_cast<unsigned char>(value[begin]))) {
        ++begin;
    }
    std::size_t end = value.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
        --end;
    }
    return value.substr(begin, end - begin);
}

std::string lower(const std::string& value) {
    std::string result = value;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

bool validEmail(const std::string& value) {
    const std::string email = trim(value);
    const std::size_t at = email.find('@');
    if (at == std::string::npos || at == 0 || at + 1 >= email.size()) {
        return false;
    }
    if (email.find('@', at + 1) != std::string::npos) {
        return false;
    }
    const std::size_t dot = email.rfind('.');
    if (dot == std::string::npos || dot < at + 2 || dot + 2 >= email.size()) {
        return false;
    }
    for (char c : email) {
        const unsigned char uc = static_cast<unsigned char>(c);
        if (std::isspace(uc) || std::iscntrl(uc)) {
            return false;
        }
    }
    return true;
}

bool validUsername(const std::string& value) {
    if (value.size() < 3 || value.size() > 20) {
        return false;
    }
    for (char c : value) {
        const unsigned char uc = static_cast<unsigned char>(c);
        if (!std::isalnum(uc) && c != '_') {
            return false;
        }
    }
    return true;
}

bool strongPassword(const std::string& value) {
    if (value.size() < 8) {
        return false;
    }
    bool letter = false;
    bool digit = false;
    for (char c : value) {
        const unsigned char uc = static_cast<unsigned char>(c);
        letter = letter || std::isalpha(uc) != 0;
        digit = digit || std::isdigit(uc) != 0;
    }
    return letter && digit;
}

std::string sha256Hex(const std::string& value) {
    Sha256 hash;
    hash.update(reinterpret_cast<const unsigned char*>(value.data()), value.size());
    return hash.finalHex();
}

std::string randomHex(std::size_t bytes) {
    std::uniform_int_distribution<int> distribution(0, 255);
    std::ostringstream out;
    out << std::hex << std::setfill('0');
    for (std::size_t i = 0; i < bytes; ++i) {
        out << std::setw(2) << distribution(rng());
    }
    return out.str();
}

bool Store::load(const std::filesystem::path& path) {
    path_ = path;
    users_.clear();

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
        if (root.contains("users") && root.at("users").is_array()) {
            for (const json& item : root.at("users")) {
                if (item.is_object()) {
                    User user = fromJson(item);
                    if (!user.email.empty() && !user.password_hash.empty()) {
                        users_.push_back(std::move(user));
                    }
                }
            }
        }
    } catch (...) {
        return false;
    }
    return true;
}

AuthResult Store::signUp(const RegisterInput& input, User& out_user) {
    const std::string full_name = trim(input.full_name);
    const std::string email = lower(trim(input.email));
    const std::string username = trim(input.username);

    if (!validEmail(email)) {
        return {false, "Enter a valid email address.", "email"};
    }
    if (!validUsername(username)) {
        return {false, "Usernames are 3-20 letters, numbers, or underscores.", "username"};
    }
    if (!strongPassword(input.password)) {
        return {false, "Use at least 8 characters with a letter and a number.", "password"};
    }
    if (emailExists(email)) {
        return {false, "That email is already registered.", "email"};
    }
    if (usernameExists(username)) {
        return {false, "That username is already taken.", "username"};
    }

    User user;
    user.id = randomHex(12);
    user.full_name = full_name;
    user.email = email;
    user.username = username;
    user.password_salt = randomHex(16);
    user.password_hash = sha256Hex(user.password_salt + ":" + input.password);
    user.date_of_birth = trim(input.date_of_birth);
    user.is_official = input.is_official;
    user.badge_number = input.is_official ? trim(input.badge_number) : std::string{};
    user.access_code = trim(input.access_code).empty() ? "N/A" : trim(input.access_code);
    user.avatar_path = trim(input.avatar_path);
    user.created_at = isoNow();

    users_.push_back(user);
    if (!save()) {
        users_.pop_back();
        return {false, "Could not save your account. Check data/users.json permissions.", ""};
    }

    out_user = user;
    return {true, "Account created.", ""};
}

AuthResult Store::signIn(const std::string& identifier, const std::string& password, User& out_user) const {
    const std::string needle = lower(trim(identifier));
    if (needle.empty() || password.empty()) {
        return {false, "Enter your email and password.", ""};
    }

    for (const User& user : users_) {
        const bool matches_id = lower(user.email) == needle || lower(user.username) == needle;
        if (!matches_id) {
            continue;
        }
        const std::string candidate = sha256Hex(user.password_salt + ":" + password);
        if (candidate == user.password_hash) {
            out_user = user;
            return {true, "Signed in.", ""};
        }
    }
    return {false, "Invalid email or password.", ""};
}

bool Store::emailExists(const std::string& email) const {
    const std::string needle = lower(email);
    return std::any_of(users_.begin(), users_.end(), [&](const User& user) {
        return lower(user.email) == needle;
    });
}

bool Store::usernameExists(const std::string& username) const {
    const std::string needle = lower(username);
    return std::any_of(users_.begin(), users_.end(), [&](const User& user) {
        return lower(user.username) == needle;
    });
}

bool Store::save() const {
    try {
        std::error_code ec;
        std::filesystem::create_directories(path_.parent_path(), ec);
        const std::filesystem::path temporary = path_.parent_path() / "users.json.tmp";
        {
            std::ofstream output(temporary, std::ios::trunc);
            if (!output.is_open()) {
                return false;
            }
            json root;
            root["schema"] = 1;
            root["users"] = json::array();
            for (const User& user : users_) {
                root["users"].push_back(toJson(user));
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

} // namespace auth
