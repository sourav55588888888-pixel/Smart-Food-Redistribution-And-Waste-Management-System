#include "services/food_service.h"

json addFood(App& app, const FoodInput& input) {
        std::string type = input.type;
        std::string id = app.inventory.generateId();
        time_t now = nowTs();
        FoodItem* f = nullptr;
        if (type == "RAW") {
            f = new RawFood(id, input.name, input.quantity, input.unit,
                            input.price, app.canteen.getId(), now, input.storageType,
                            input.shelfLifeDays);
        } else if (type == "PREPARED") {
            double ago = input.cookedHoursAgo;
            if (!std::isfinite(ago) || ago < 0 || ago > static_cast<double>(now) / 3600.0) throw std::invalid_argument("Cooked hours ago must describe a time between 1970 and now");
            f = new PreparedFood(id, input.name, input.quantity, input.unit,
                                 input.price, app.canteen.getId(), now,
                                 now - static_cast<time_t>(ago * 3600), input.consumeWithinHours);
        } else {
            throw std::invalid_argument("Type must be RAW or PREPARED");
        }
        app.canteen.addFoodItem(app.inventory, f);
        app.prediction.recordDailyWaste(f->getType(), fmtDate(now), f->getQuantity());
        app.saveAll();
        return f->toJson();
}
