#include "app/config.h"
#include <stdexcept>

Config Config::parse(int argc, char* argv[]) {
    Config config;
    std::filesystem::path root = std::filesystem::current_path();
    // Locate the project from either the working directory or executable directory.
    for (const auto& candidate : {root, std::filesystem::absolute(argv[0]).parent_path()}) {
        auto dir = candidate;
        for (int depth = 0; depth < 4; ++depth) {
            if (std::filesystem::exists(dir / "frontend/index.html")) { root = dir; break; }
            dir = dir.parent_path();
        }
        if (std::filesystem::exists(root / "frontend/index.html")) break;
    }
    config.frontend = root / "frontend";
    config.data = root / "data";
    for (int i = 1; i < argc; ++i) {
        const std::string option = argv[i];
        if (option == "--demo") { config.demo = true; continue; }
        if (option == "--help" || option == "-h") { config.help = true; continue; }
        if (option != "--port" && option != "--host" && option != "--data-dir" && option != "--frontend-dir")
            throw std::invalid_argument("Unknown option: " + option);
        if (++i >= argc) throw std::invalid_argument("Missing value for " + option);
        const std::string value = argv[i];
        if (option == "--port") {
            if (value.empty() || value.find_first_not_of("0123456789") != std::string::npos)
                throw std::invalid_argument("Port must be an integer between 1 and 65535");
            try { config.port = std::stoi(value); }
            catch (const std::exception&) { throw std::invalid_argument("Port must be between 1 and 65535"); }
            if (config.port < 1 || config.port > 65535) throw std::invalid_argument("Port must be between 1 and 65535");
        } else if (option == "--host") config.host = value;
        else if (option == "--data-dir") config.data = std::filesystem::absolute(value);
        else config.frontend = std::filesystem::absolute(value);
    }
    return config;
}
