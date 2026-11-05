#include "app/application.h"
#include "app/config.h"
#include "core/numbers.h"
#include "services/food_service.h"
#include <chrono>
#include <filesystem>
#include <limits>

namespace {
int checks = 0;
void check(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
    ++checks;
}
template<class F> bool invalid(F fn) {
    try { fn(); } catch (const std::invalid_argument&) { return true; }
    return false;
}
}

int main() {
    const auto directory = std::filesystem::temp_directory_path() /
        ("foodbridge-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        check(parseNumber(" 12.5 ") == 12.5, "Decimal numeric strings");
        for (const auto* value : {"12abc", "NaN", "inf", "1e9999", ""})
            check(invalid([&] { parseNumber(value); }), "Invalid numeric string accepted");
        check(invalid([] { checkedInteger(2.5); }), "Fractional integer accepted");
        check(invalid([] { checkedInteger(1e30); }), "Integer overflow accepted");
        check(invalid([] { RawFood("F", "Rice", std::numeric_limits<double>::infinity(), "kg", 1, "C", nowTs(), "Room", 2); }), "Infinite quantity accepted");
        check(invalid([] { NGO("N", "Help", "9876543210", "X", std::numeric_limits<double>::quiet_NaN()); }), "NaN capacity accepted");
        std::filesystem::create_directories(directory);
        std::string foodId, pendingId;
        {
            App app(directory.string());
            app.seed();
            auto food = addFood(app, FoodInput{"RAW", "Roundtrip rice", "kg", "Room", 3, 2, 0, 0, 7});
            foodId = food["id"];
            auto order = app.ngos.findNGO("N101")->placeOrder(app.queue.generateId(), *app.inventory.findItem(foodId), 1);
            pendingId = order.getOrderId();
            app.queue.enqueueOrder(order);
            app.saveAll();
        }
        {
            App app(directory.string());
            app.loadAll();
            check(app.inventory.findItem(foodId) != nullptr, "Food persistence");
            check(app.ngos.size() == 4, "NGO persistence");
            check(app.log.size() == 5, "Transaction persistence");
            check(app.queue.size() == 1 && app.queue.snapshot()[0].getOrderId() == pendingId, "Pending FIFO persistence");
            check(app.prediction.daysStored() >= 56, "History persistence");
            check(app.graph.nodeCount() == 9, "Graph persistence");
            auto processed = app.engine.processQueue();
            check(processed[0].getStatus() == "CONFIRMED", "Restored order processed");
            check(app.inventory.findItem(foodId)->getQuantity() == 2, "Restored inventory reduced");
            app.log.updateStatus(pendingId, "PICKED_UP");
            app.log.updateStatus(pendingId, "DISTRIBUTED");
            app.saveAll();
        }
        {
            App app(directory.string());
            app.loadAll();
            check(app.log.find(pendingId)->getStatus() == "DISTRIBUTED", "Lifecycle persistence");
            check(app.queue.empty(), "Processed queue stays empty after restart");
        }
        {
            App missing((directory / "missing").string());
            bool failed = false;
            try { missing.saveAll(); } catch (const std::ios_base::failure&) { failed = true; }
            check(failed, "Failed save reported as successful");
        }
        std::filesystem::remove_all(directory);
        std::cout << "All " << checks << " regression checks passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::filesystem::remove_all(directory);
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
