#include "http/routes.h"
#include "http/helpers.h"

void registerPredictionRoutes(httplib::Server& svr, App& app) {
    // ---------------- Prediction ----------------
    svr.Get("/api/prediction", guarded(app, [&](const httplib::Request& req, httplib::Response& res) {
        int N = req.has_param("window") ? checkedInteger(parseNumber(req.get_param_value("window"))) : 7;
        if (N < 1 || N > 14) throw std::invalid_argument("Window must be between 1 and 14 days");
        sendJson(res, app.prediction.toJson(N));
    }));

    
}
