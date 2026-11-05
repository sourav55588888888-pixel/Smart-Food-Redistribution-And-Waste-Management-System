#pragma once
#include "core/dsa.h"
#include "core/utilities.h"

class EngineLog {
    LinkedList<std::string> entries;
    const int cap = 60;

public:
    void add(const std::string& structure, const std::string& msg) {
        time_t t = nowTs();
        std::tm tmv = *std::localtime(&t);
        char buf[12];
        std::strftime(buf, sizeof buf, "%H:%M:%S", &tmv);
        entries.pushFront(std::string(buf) + "|" + structure + "|" + msg);
        if (entries.size() > cap) entries.removeLast();
    }
    json toJson() const {
        json arr = json::array();
        entries.forEach([&](const std::string& e) {
            auto p = split(e);
            arr.push_back({{"time", p[0]}, {"structure", p[1]}, {"message", p.size() > 2 ? p[2] : ""}});
        });
        return arr;
    }
};
inline EngineLog& engineLog() { static EngineLog log; return log; }

inline std::string num(double v) {
    std::ostringstream o;
    o << round2(v);
    return o.str();
}
