#pragma once
#include <filesystem>
#include <string>

struct Config {
    int port = 8080;
    std::string host = "127.0.0.1";
    std::filesystem::path frontend;
    std::filesystem::path data;
    bool demo = false;
    bool help = false;
    static Config parse(int argc, char* argv[]);
};
