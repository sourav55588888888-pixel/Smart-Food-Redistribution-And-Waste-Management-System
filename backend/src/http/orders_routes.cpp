#include "http/routes.h"
#include "http/helpers.h"

void registerOrdersRoutes(httplib::Server& svr, App& app) {
    // ---------------- Orders / Queue ----------------
    // POST /api/order { ngoId, foodItemId, quantity }  -> goes into the FIFO queue
    svr.Post("/api/order", guarded(app, [&](const httplib::Request& req, httplib::Response& res) {
        json b = body(req);
        NGO* ngo = app.ngos.findNGO(strField(b, "ngoId"));
        if (!ngo) throw std::invalid_argument("Unknown NGO ID");
        FoodItem* item = app.inventory.findItem(strField(b, "foodItemId"));
        if (!item) throw std::invalid_argument("Food item not found");
        Order o = ngo->placeOrder(app.queue.generateId(), *item, numField(b, "quantity"));
        app.queue.enqueueOrder(o);
        app.saveAll();
        sendJson(res, json{{"order", o.toJson()}, {"queuePosition", app.queue.size()}}, 201);
    }));

    svr.Get("/api/queue", guarded(app, [&](const httplib::Request&, httplib::Response& res) {
        json arr = json::array();
        int pos = 1;
        for (const Order& o : app.queue.snapshot()) { json j = o.toJson(); j["position"] = pos++; arr.push_back(j); }
        sendJson(res, json{{"items", arr}});
    }));

    svr.Post("/api/queue/process", guarded(app, [&](const httplib::Request&, httplib::Response& res) {
        json arr = json::array();
        for (const Order& o : app.engine.processQueue()) arr.push_back(o.toJson());
        app.saveAll();
        sendJson(res, json{{"processed", arr}});
    }));

    // ---------------- Transactions ----------------
    svr.Get("/api/transactions", guarded(app, [&](const httplib::Request& req, httplib::Response& res) {
        int n = req.has_param("n") ? checkedInteger(parseNumber(req.get_param_value("n"))) : -1;
        json arr = json::array();
        for (const Order& o : app.log.getRecent(n)) arr.push_back(o.toJson());
        sendJson(res, json{{"items", arr}, {"stackDepth", app.log.size()}});
    }));

    // POST /api/transactions/O1006/status { status: PICKED_UP | DISTRIBUTED }
    svr.Post(R"(/api/transactions/(\w+)/status)", guarded(app, [&](const httplib::Request& req, httplib::Response& res) {
        json b = body(req);
        app.log.updateStatus(req.matches[1], strField(b, "status"));
        app.saveAll();
        sendJson(res, app.log.find(req.matches[1])->toJson());
    }));

    
}
