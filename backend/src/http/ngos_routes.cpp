#include "http/routes.h"
#include "http/helpers.h"

void registerNgosRoutes(httplib::Server& svr, App& app) {
    // ---------------- NGOs ----------------
    svr.Get("/api/ngos", guarded(app, [&](const httplib::Request&, httplib::Response& res) {
        json arr = json::array();
        std::string today = fmtDate(nowTs());
        for (const NGO& n : app.ngos.all()) {
            json j = n.toJson();
            j["usedToday"] = round2(app.log.confirmedQtyOn(n.getId(), today));
            j["bucket"] = app.ngos.bucketOf(n.getId());
            arr.push_back(j);
        }
        sendJson(res, json{{"items", arr}});
    }));

    svr.Get(R"(/api/ngos/(\w+))", guarded(app, [&](const httplib::Request& req, httplib::Response& res) {
        std::string id = req.matches[1];
        NGO* n = app.ngos.findNGO(id);   // O(1) hash lookup
        if (!n) return sendError(res, "NGO not found", 404);
        json hist = json::array();
        for (const Order& o : n->viewHistory(app.log)) hist.push_back(o.toJson());
        json pending = json::array();
        for (const Order& o : app.queue.snapshot()) if (o.getNgoId() == id) pending.push_back(o.toJson());
        json j = n->toJson();
        j["usedToday"] = round2(app.log.confirmedQtyOn(id, fmtDate(nowTs())));
        j["bucket"] = app.ngos.bucketOf(id);
        sendJson(res, json{{"ngo", j}, {"history", hist}, {"pending", pending}});
    }));

    // POST /api/ngos { name, contactNumber, address, capacityPerDay, landmark, distanceKm }
    svr.Post("/api/ngos", guarded(app, [&](const httplib::Request& req, httplib::Response& res) {
        json b = body(req);
        std::string id = app.ngos.generateId();
        NGO n(id, strField(b, "name"), strField(b, "contactNumber"), strField(b, "address"), numField(b, "capacityPerDay"));
        std::string landmark = strField(b, "landmark");
        double dist = numField(b, "distanceKm", 0);
        if (!landmark.empty() && dist <= 0) throw std::invalid_argument("Distance from landmark must be greater than zero");
        app.ngos.registerNGO(n);
        if (!landmark.empty()) {
            app.graph.addEdge(id, landmark, dist);
            engineLog().add("Graph", "Added edge " + id + " <-> " + landmark + " (" + num(dist) + " km)");
        }
        app.saveAll();
        sendJson(res, json{{"ngo", n.toJson()}, {"bucket", app.ngos.bucketOf(id)}}, 201);
    }));

    
}
