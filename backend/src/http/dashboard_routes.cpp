#include "http/routes.h"
#include "http/helpers.h"

void registerDashboardRoutes(httplib::Server& svr, App& app) {
    // ---------------- Canteen ----------------
    svr.Get("/api/canteen", guarded(app, [&](const httplib::Request&, httplib::Response& res) {
        sendJson(res, app.canteen.toJson());
    }));

    // ---------------- Stats / engine log ----------------
    svr.Get("/api/stats", guarded(app, [&](const httplib::Request&, httplib::Response& res) {
        double availQty = 0, availValue = 0;
        int urgent = 0, expired = 0, items = 0;
        app.inventory.forEach([&](FoodItem* f) {
            if (f->isExpired()) { expired++; return; }
            items++;
            availQty += f->getQuantity();
            availValue += f->getQuantity() * f->getPrice();
            std::string lv = f->urgencyLevel();
            if (lv == "CRITICAL" || lv == "HIGH") urgent++;
        });
        int confirmed = 0, rejected = 0, distributed = 0;
        double savedQty = 0, revenue = 0;
        app.log.forEach([&](const Order& o) {
            if (o.countsAsSaved()) { confirmed++; savedQty += o.getQuantity(); revenue += o.getAmount(); }
            if (o.getStatus() == "REJECTED") rejected++;
            if (o.getStatus() == "DISTRIBUTED") distributed++;
        });
        double accRaw = 0, accPrep = 0;
        app.prediction.backtest("RAW", 7, accRaw);
        app.prediction.backtest("PREPARED", 7, accPrep);

        sendJson(res, json{
            {"availableItems", items}, {"availableQty", round2(availQty)}, {"availableValue", round2(availValue)},
            {"urgentItems", urgent}, {"expiredItems", expired},
            {"pendingOrders", app.queue.size()}, {"transactions", app.log.size()},
            {"confirmed", confirmed}, {"rejected", rejected}, {"distributed", distributed},
            {"foodSavedKg", round2(savedQty)}, {"mealsEquivalent", static_cast<int>(savedQty / 0.4)},
            {"revenue", round2(revenue)}, {"ngoCount", app.ngos.size()},
            {"predictionAccuracy", round2((accRaw + accPrep) / 2)},
            {"structures", {
                {"linkedList", app.inventory.size()}, {"minHeap", app.inventory.heapSize()},
                {"queue", app.queue.size()}, {"stack", app.log.size()},
                {"hashTable", app.ngos.size()}, {"hashBuckets", app.ngos.buckets()},
                {"historyDays", app.prediction.daysStored()}, {"graphNodes", app.graph.nodeCount()}
            }}
        });
    }));

    svr.Get("/api/log", guarded(app, [&](const httplib::Request&, httplib::Response& res) {
        sendJson(res, json{{"items", engineLog().toJson()}});
    }));

    
}
