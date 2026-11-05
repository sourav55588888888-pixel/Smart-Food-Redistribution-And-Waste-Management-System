#pragma once
#include <string>
#include <ctime>
#include <cmath>
#include <cctype>
#include <algorithm>
#include <sstream>
#include <iostream>
#include <stdexcept>
#include <vector>
#include "json.hpp"

using json = nlohmann::json;

inline time_t nowTs() { return std::time(nullptr); }
inline double hoursBetween(time_t from, time_t to) { return std::difftime(to, from) / 3600.0; }
inline double round2(double v) { return std::round(v * 100.0) / 100.0; }

inline std::string fmtDate(time_t t) {
    std::tm tmv = *std::localtime(&t);
    char buf[16];
    std::strftime(buf, sizeof buf, "%Y-%m-%d", &tmv);
    return buf;
}
inline std::string fmtTime(time_t t) {
    std::tm tmv = *std::localtime(&t);
    char buf[32];
    std::strftime(buf, sizeof buf, "%d %b %Y, %H:%M", &tmv);
    return buf;
}

inline std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}
// '|' is the field separator in our data files, so keep it out of text fields
inline std::string clean(const std::string& s) {
    std::string out = trim(s);
    for (char& c : out) if (c == '|' || c == '\n' || c == '\r') c = '/';
    return out;
}
inline std::vector<std::string> split(const std::string& s, char sep = '|') {
    std::vector<std::string> parts;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, sep)) parts.push_back(item);
    if (!s.empty() && s.back() == sep) parts.push_back("");
    return parts;
}
