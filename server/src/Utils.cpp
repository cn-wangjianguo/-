#include "Utils.h"

#include <crypt.h>
#include <cerrno>
#include <iomanip>
#include <openssl/evp.h>
#include <random>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>
#include <fstream>

std::string trim(const std::string &value) {
    size_t first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::vector<std::string> split(const std::string &value, char delimiter) {
    std::vector<std::string> parts;
    std::string item;
    std::istringstream iss(value);
    while (std::getline(iss, item, delimiter)) {
        parts.push_back(item);
    }
    return parts;
}

std::string nowDateTime() {
    std::time_t t = std::time(nullptr);
    std::tm tmv;
    localtime_r(&t, &tmv);
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &tmv);
    return buffer;
}

std::string compactDateTime() {
    std::time_t t = std::time(nullptr);
    std::tm tmv;
    localtime_r(&t, &tmv);
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%Y%m%d_%H%M%S", &tmv);
    return buffer;
}

std::string randomSalt(size_t length) {
    static const char chars[] =
        "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<size_t> dist(0, sizeof(chars) - 2);
    std::string out;
    for (size_t i = 0; i < length; ++i) {
        out.push_back(chars[dist(gen)]);
    }
    return out;
}

std::string md5Hex(const std::string &text) {
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int digestLength = 0;
    EVP_Digest(text.data(), text.size(), digest, &digestLength, EVP_md5(), nullptr);
    std::ostringstream os;
    os << std::hex << std::setfill('0');
    for (unsigned int i = 0; i < digestLength; ++i) {
        os << std::setw(2) << static_cast<int>(digest[i]);
    }
    return os.str();
}

std::string cryptPassword(const std::string &password, const std::string &setting) {
    char *result = crypt(password.c_str(), setting.c_str());
    return result ? std::string(result) : std::string();
}

std::string makeToken(const std::string &username) {
    return md5Hex(username + "|" + nowDateTime() + "|" + randomSalt(16));
}

std::string shellQuote(const std::string &value) {
    std::string out = "'";
    for (char c : value) {
        if (c == '\'') {
            out += "'\\''";
        } else {
            out.push_back(c);
        }
    }
    out.push_back('\'');
    return out;
}

bool ensureDirectory(const std::string &path) {
    if (path.empty()) {
        return false;
    }
    std::string current;
    if (path[0] == '/') {
        current = "/";
    }
    std::vector<std::string> parts = split(path, '/');
    for (const std::string &part : parts) {
        if (part.empty()) {
            continue;
        }
        if (!current.empty() && current.back() != '/') {
            current += "/";
        }
        current += part;
        if (::mkdir(current.c_str(), 0755) != 0 && errno != EEXIST) {
            return false;
        }
    }
    return true;
}

bool fileExists(const std::string &path) {
    struct stat st;
    return ::stat(path.c_str(), &st) == 0;
}

long long fileSize(const std::string &path) {
    struct stat st;
    if (::stat(path.c_str(), &st) == 0) {
        return static_cast<long long>(st.st_size);
    }
    return 0;
}

std::string readSmallTextFile(const std::string &path, size_t maxBytes) {
    std::ifstream in(path.c_str(), std::ios::binary);
    if (!in) {
        return "";
    }
    std::string content;
    content.resize(maxBytes);
    in.read(&content[0], static_cast<std::streamsize>(maxBytes));
    content.resize(static_cast<size_t>(in.gcount()));
    return content;
}
