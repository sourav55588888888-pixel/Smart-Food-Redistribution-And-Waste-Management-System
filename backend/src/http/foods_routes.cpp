#include "services/food_service.h"
#include "http/routes.h"
#include "http/helpers.h"

void registerFoodsRoutes(httplib::Server& svr, App& app) {
    // ---------------- Foods ----------------
    // GET /api/foods?sort=urgency|price|name&maxPrice=50&type=RAW|PREPARED&includeExpired=1
    svr.Get("/api/foods", guarded(app, [&](const httplib::Request& req, httplib::Response& res) {
        std::string sort = req.has_param("sort") ? req.get_param_value("sort") : "urgency";
        std::string type = req.has_param("type") ? req.get_param_value("type") : "";
        double maxPrice = -1;
        if (req.has_param("maxPrice") && !req.get_param_value("maxPrice").empty())
            maxPrice = parseNumber(req.get_param_value("maxPrice"));
        bool includeExpired = !req.has_param("includeExpired") || req.get_param_value("includeExpired") != "0";

        SortInfo info;
        auto list = app.inventory.getSortedList(sort, maxPrice, type, includeExpired, info);
        json items = json::array();
        for (FoodItem* f : list) items.push_back(f->toJson());

        json meta = {{"algorithm", info.algorithm}, {"comparisons", info.comparisons},
                     {"structure", "LinkedList -> array"}, {"total", info.beforeFilter}};
        if (maxPrice >= 0) {
            meta["binarySearch"] = {{"maxPrice", maxPrice}, {"steps", info.searchSteps}, {"kept", list.size()}};
            engineLog().add("BinarySearch", "upperBound(price <= " + num(maxPrice) + ") in " +
                            std::to_string(info.searchSteps) + " steps -> " + std::to_string(list.size()) + " items");
        }
        sendJson(res, json{{"items", items}, {"meta", meta}});
    }));

    svr.Get("/api/foods/urgent", guarded(app, [&](const httplib::Request& req, httplib::Response& res) {
        int k = req.has_param("k") ? checkedInteger(parseNumber(req.get_param_value("k"))) : 3;
        json items = json::array();
        for (FoodItem* f : app.inventory.getMostUrgent(k)) items.push_back(f->toJson());
        sendJson(res, json{{"items", items}, {"heapSize", app.inventory.heapSize()}});
    }));

    svr.Get(R"(/api/foods/(\w+))", guarded(app, [&](const httplib::Request& req, httplib::Response& res) {
        int steps = 0;
        FoodItem* f = app.inventory.binaryFindById(req.matches[1], steps);
        if (!f) return sendError(res, "Food item not found", 404);
        sendJson(res, json{{"item", f->toJson()}, {"binarySearchSteps", steps}});
    }));

    // POST /api/foods  { type, name, quantity, unit, price, storageType, shelfLifeDays, cookedHoursAgo, consumeWithinHours }
    svr.Post("/api/foods", guarded(app, [&](const httplib::Request& req, httplib::Response& res) {
        json b = body(req);
        const FoodInput input{
            strField(b, "type", "RAW"), strField(b, "name"), strField(b, "unit", "kg"),
            strField(b, "storageType", "Room"), numField(b, "quantity"), numField(b, "price"),
            numField(b, "cookedHoursAgo"), numField(b, "consumeWithinHours"),
            checkedInteger(numField(b, "shelfLifeDays"))
        };
        sendJson(res, json{{"item", addFood(app, input)}}, 201);
    }));

    svr.Delete(R"(/api/foods/(\w+))", guarded(app, [&](const httplib::Request& req, httplib::Response& res) {
        if (!app.canteen.removeFoodItem(app.inventory, req.matches[1])) return sendError(res, "Food item not found", 404);
        app.saveAll();
        sendJson(res, json{{"removed", std::string(req.matches[1])}});
    }));

    
}
