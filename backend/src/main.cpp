#include "app/config.h"
#include "app/application.h"
#include "app/demo.h"
#include "http/server.h"

int main(int argc, char* argv[]) {
    try {
        const auto config = Config::parse(argc, argv);
        if (config.help) {
            std::cout << "FoodBridge [--port 8080] [--host 127.0.0.1] [--data-dir PATH]\n"
                         "           [--frontend-dir PATH] [--demo] [--help]\n";
            return 0;
        }
        App app(config.data.string());
        if (app.store.exists("foods.txt")) app.loadAll();
        else {
            app.seed();
            if (!config.demo) {
                std::filesystem::create_directories(config.data);
                app.saveAll();
            }
        }
        return config.demo ? runDemo(app) : runServer(app, config);
    } catch (const std::exception& error) {
        std::cerr << "FoodBridge: " << error.what() << '\n';
        return 1;
    }
}
