#include "http/server.h"
#include "http/routes.h"

int runServer(App& app, const Config& config) {
    httplib::Server server;
    // Bounded worker count is sufficient for this serialized classroom application.
    server.new_task_queue = [] { return new httplib::ThreadPool(4); };
    registerFoodsRoutes(server, app);
    registerNgosRoutes(server, app);
    registerOrdersRoutes(server, app);
    registerPredictionRoutes(server, app);
    registerGraphRoutes(server, app);
    registerDashboardRoutes(server, app);
    if (!server.set_mount_point("/", config.frontend.string()))
        throw std::runtime_error("Frontend folder not found: " + config.frontend.string());
    std::cout << "FoodBridge: http://" << config.host << ':' << config.port
              << "\nData: " << config.data.string() << "\nPress Ctrl+C to stop.\n" << std::flush;
    if (!server.listen(config.host, config.port))
        throw std::runtime_error("Cannot listen on port " + std::to_string(config.port) + "; try --port 9090");
    return 0;
}
