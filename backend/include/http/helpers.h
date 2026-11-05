#pragma once
#include "httplib.h"
#include "core/numbers.h"
#include "app/application.h"

inline void sendJson(httplib::Response& res, const json& j, int status = 200) {
    res.status = status;
    res.set_content(j.dump(), "application/json; charset=utf-8");
}
inline void sendError(httplib::Response& res, const std::string& msg, int status = 400) {
    sendJson(res, json{{"error", msg}}, status);
}
inline json body(const httplib::Request& req) {
    if (req.body.empty()) return json::object();
    auto value = json::parse(req.body);
    if (!value.is_object()) throw std::invalid_argument("Request body must be a JSON object");
    return value;
}
inline double numField(const json& j, const char* key, double def = 0) {
    if (!j.contains(key) || j[key].is_null()) return def;
    if (j[key].is_number()) {
        const auto value = j[key].get<double>();
        if (!std::isfinite(value)) throw std::invalid_argument("Number must be finite");
        return value;
    }
    if (j[key].is_string()) {
        std::string s = trim(j[key].get<std::string>());
        if (s.empty()) return def;
        try { return parseNumber(s); } catch (...) { throw std::invalid_argument(std::string("Field '") + key + "' must be a number"); }
    }
    throw std::invalid_argument(std::string("Field '") + key + "' must be a number");
}
inline std::string strField(const json& j, const char* key, const std::string& def = "") {
    if (!j.contains(key) || j[key].is_null()) return def;
    if (j[key].is_string()) return j[key].get<std::string>();
    return j[key].dump();
}

// Every handler runs under one mutex and converts exceptions to JSON errors
template <typename F>
httplib::Server::Handler guarded(App& app, F f) {
    return [&app, f](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(app.mutex);
        try { f(req, res); }
        catch (const json::exception& e) { sendError(res, std::string("Invalid JSON: ") + e.what(), 400); }
        catch (const std::invalid_argument& e) { sendError(res, e.what(), 400); }
        catch (const std::exception& e) { sendError(res, e.what(), 500); }
    };
}
