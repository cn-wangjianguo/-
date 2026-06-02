#ifndef SMARTHOME_UTILS_H
#define SMARTHOME_UTILS_H

#include <ctime>
#include <string>
#include <vector>

std::string trim(const std::string &value);
std::vector<std::string> split(const std::string &value, char delimiter);
std::string nowDateTime();
std::string compactDateTime();
std::string randomSalt(size_t length);
std::string makeToken(const std::string &username);
std::string md5Hex(const std::string &text);
std::string cryptPassword(const std::string &password, const std::string &setting);
std::string shellQuote(const std::string &value);
bool ensureDirectory(const std::string &path);
bool fileExists(const std::string &path);
long long fileSize(const std::string &path);
std::string readSmallTextFile(const std::string &path, size_t maxBytes);

#endif
