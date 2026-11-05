#pragma once
#include "core/utilities.h"

class Order {
private:
    std::string orderId, foodItemId, foodName, foodType, ngoId, ngoName, unit;
    std::string status = "PENDING";
    std::string reason;
    double quantity = 0, amount = 0;
    time_t timestamp = 0, updatedAt = 0;

public:
    Order() = default;
    Order(const std::string& orderId, const std::string& foodItemId, const std::string& foodName,
          const std::string& foodType, const std::string& ngoId, const std::string& ngoName,
          double quantity, const std::string& unit, double amount)
        : orderId(orderId), foodItemId(foodItemId), foodName(foodName), foodType(foodType),
          ngoId(ngoId), ngoName(ngoName), unit(unit), quantity(quantity), amount(amount),
          timestamp(nowTs()), updatedAt(nowTs()) {
        if (!std::isfinite(quantity) || quantity <= 0) throw std::invalid_argument("Order quantity must be greater than zero");
    }

    void confirm() { status = "CONFIRMED"; reason = ""; updatedAt = nowTs(); }
    void reject(const std::string& why) { status = "REJECTED"; reason = clean(why); amount = 0; updatedAt = nowTs(); }
    void cancel() { status = "CANCELLED"; updatedAt = nowTs(); }

    // Allowed transitions after confirmation
    void advanceTo(const std::string& next) {
        if (next == "PICKED_UP" && status == "CONFIRMED") status = next;
        else if (next == "DISTRIBUTED" && status == "PICKED_UP") status = next;
        else throw std::invalid_argument("Cannot move order from " + status + " to " + next);
        updatedAt = nowTs();
    }

    bool countsAsSaved() const { return status == "CONFIRMED" || status == "PICKED_UP" || status == "DISTRIBUTED"; }

    // getters
    const std::string& getOrderId() const { return orderId; }
    const std::string& getFoodItemId() const { return foodItemId; }
    const std::string& getFoodName() const { return foodName; }
    const std::string& getNgoId() const { return ngoId; }
    const std::string& getStatus() const { return status; }
    double getQuantity() const { return quantity; }
    double getAmount() const { return amount; }
    time_t getTimestamp() const { return timestamp; }
    void setAmount(double a) { if (!std::isfinite(a) || a < 0) throw std::invalid_argument("Amount cannot be negative"); amount = a; }

    json toJson() const {
        return json{
            {"orderId", orderId}, {"foodItemId", foodItemId}, {"foodName", foodName}, {"foodType", foodType},
            {"ngoId", ngoId}, {"ngoName", ngoName}, {"quantity", round2(quantity)}, {"unit", unit},
            {"amount", round2(amount)}, {"status", status}, {"reason", reason},
            {"timestamp", fmtTime(timestamp)}, {"updatedAt", fmtTime(updatedAt)},
            {"date", fmtDate(timestamp)}
        };
    }

    std::string serialize() const {
        std::ostringstream o;
        o << orderId << '|' << foodItemId << '|' << clean(foodName) << '|' << foodType << '|' << ngoId << '|'
          << clean(ngoName) << '|' << quantity << '|' << unit << '|' << amount << '|' << status << '|'
          << clean(reason) << '|' << static_cast<long long>(timestamp) << '|' << static_cast<long long>(updatedAt);
        return o.str();
    }

    static Order deserialize(const std::string& line) {
        auto p = split(line);
        if (p.size() < 13) throw std::runtime_error("Corrupt order record: " + line);
        Order o(p[0], p[1], p[2], p[3], p[4], p[5], std::stod(p[6]), p[7], std::stod(p[8]));
        o.status = p[9];
        o.reason = p[10];
        o.timestamp = static_cast<time_t>(std::stoll(p[11]));
        o.updatedAt = static_cast<time_t>(std::stoll(p[12]));
        return o;
    }
};
