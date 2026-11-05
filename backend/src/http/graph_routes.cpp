#include "http/routes.h"
#include "http/helpers.h"

void registerGraphRoutes(httplib::Server& svr, App& app) {
    // ---------------- Graph / nearest NGO ----------------
    svr.Get("/api/nearest", guarded(app, [&](const httplib::Request&, httplib::Response& res) {
        auto r = app.graph.dijkstra("CANTEEN");
        struct Row { std::string id, name; double dist; std::vector<std::string> path; };
        std::vector<NGO> all = app.ngos.all();
        int m = static_cast<int>(all.size());
        Row* rows = new Row[m > 0 ? m : 1];
        int k = 0;
        for (const NGO& n : all) {
            int idx = app.graph.indexOf(n.getId());
            double d = (idx >= 0) ? r.dist[idx] : std::numeric_limits<double>::infinity();
            rows[k++] = Row{n.getId(), n.getName(), d, idx >= 0 && std::isfinite(d) ? app.graph.pathTo(r, idx) : std::vector<std::string>{}};
        }
        mergeSort(rows, k, [](const Row& a, const Row& b) { return a.dist < b.dist; });
        json arr = json::array();
        for (int i = 0; i < k; i++) {
            json j = {{"ngoId", rows[i].id}, {"name", rows[i].name}, {"path", rows[i].path}};
            j["distanceKm"] = std::isfinite(rows[i].dist) ? json(round2(rows[i].dist)) : json(nullptr);
            arr.push_back(j);
        }
        delete[] rows;
        engineLog().add("Graph", "Dijkstra from CANTEEN over " + std::to_string(app.graph.nodeCount()) + " nodes");
        sendJson(res, json{{"items", arr}});
    }));

    svr.Get("/api/landmarks", guarded(app, [&](const httplib::Request&, httplib::Response& res) {
        json arr = json::array();
        for (int i = 0; i < app.graph.nodeCount(); i++) {
            const std::string& nm = app.graph.nameAt(i);
            if (nm != "CANTEEN" && !app.ngos.findNGO(nm)) arr.push_back(nm);
        }
        sendJson(res, json{{"items", arr}});
    }));

    
}
