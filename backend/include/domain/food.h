#pragma once
#include "core/utilities.h"

class FoodItem {
private:
    std::string id, name, unit, canteenId;
    double quantity = 0;
    double price = 0;        // price per unit (₹) charged to the NGO
    time_t dateAdded;

public:
    FoodItem(const std::string& id, const std::string& name, double qty, const std::string& unit,
             double price, const std::string& canteenId, time_t dateAdded)
        : id(id), unit(clean(unit)), canteenId(canteenId), dateAdded(dateAdded) {
        if (!std::isfinite(qty) || qty <= 0) throw std::invalid_argument("Quantity must be greater than zero");
        setName(name);
        setQuantity(qty);
        setPrice(price);
        if (this->unit.empty()) this->unit = "kg";
    }
    virtual ~FoodItem() = default;

    // ---- pure virtual: every derived class MUST define these ----
    virtual double getUrgencyScore() const = 0;     // hours left before it spoils (lower = more urgent)
    virtual std::string display() const = 0;
    virtual std::string getType() const = 0;        // "RAW" | "PREPARED"
    virtual std::string serialize() const = 0;

    virtual json toJson() const {
        double h = getUrgencyScore();
        return json{
            {"id", id}, {"name", name}, {"type", getType()},
            {"quantity", round2(quantity)}, {"unit", unit}, {"price", round2(price)},
            {"value", round2(quantity * price)}, {"canteenId", canteenId},
            {"dateAdded", fmtTime(dateAdded)},
            {"urgencyHours", round2(h)}, {"urgencyLevel", urgencyLevel()}
        };
    }

    std::string urgencyLevel() const {
        double h = getUrgencyScore();
        if (h <= 0) return "EXPIRED";
        if (h <= 6) return "CRITICAL";
        if (h <= 24) return "HIGH";
        if (h <= 72) return "MEDIUM";
        return "LOW";
    }
    bool isExpired() const { return getUrgencyScore() <= 0; }

    // ---- getters ----
    const std::string& getId() const { return id; }
    const std::string& getName() const { return name; }
    const std::string& getUnit() const { return unit; }
    const std::string& getCanteenId() const { return canteenId; }
    double getQuantity() const { return quantity; }
    double getPrice() const { return price; }
    time_t getDateAdded() const { return dateAdded; }

    // ---- validated setters (throw on bad data) ----
    void setName(const std::string& n) {
        if (trim(n).empty()) throw std::invalid_argument("Food name cannot be empty");
        name = clean(n);
    }
    void setQuantity(double q) {
        if (q < 0 || !std::isfinite(q)) throw std::invalid_argument("Quantity cannot be negative");
        quantity = q;
    }
    void setPrice(double p) {
        if (p < 0 || !std::isfinite(p)) throw std::invalid_argument("Price cannot be negative");
        price = p;
    }

    // ---- operator overloading ----
    bool operator<(const FoodItem& other) const { return getUrgencyScore() < other.getUrgencyScore(); }
    friend std::ostream& operator<<(std::ostream& os, const FoodItem& f) { return os << f.display(); }

protected:
    std::string baseSerialize() const {
        std::ostringstream o;
        o << id << '|' << name << '|' << quantity << '|' << unit << '|' << price << '|'
          << canteenId << '|' << static_cast<long long>(dateAdded);
        return o.str();
    }
};

// =====================================================================
//  RawFood — unused ingredient stock (vegetables, grains, dairy...)
// =====================================================================
class RawFood : public FoodItem {
private:
    std::string storageType;   // Room / Refrigerated / Frozen
    int shelfLifeDays;

public:
    RawFood(const std::string& id, const std::string& name, double qty, const std::string& unit,
            double price, const std::string& canteenId, time_t added,
            const std::string& storageType, int shelfLifeDays)
        : FoodItem(id, name, qty, unit, price, canteenId, added),
          storageType(clean(storageType).empty() ? "Room" : clean(storageType)) {
        if (shelfLifeDays <= 0) throw std::invalid_argument("Shelf life must be at least 1 day");
        this->shelfLifeDays = shelfLifeDays;
    }

    // urgency = shelfLifeDays - daysSinceAdded   (computed in hours so it is comparable with PreparedFood)
    double getUrgencyScore() const override {
        return shelfLifeDays * 24.0 - hoursBetween(getDateAdded(), nowTs());
    }
    std::string getType() const override { return "RAW"; }

    std::string display() const override {
        std::ostringstream o;
        o << "[RAW]      " << getId() << "  " << getName() << "  " << getQuantity() << " " << getUnit()
          << "  @ Rs." << getPrice() << "/" << getUnit() << "  | " << storageType
          << "  | " << round2(getUrgencyScore()) << " h left (" << urgencyLevel() << ")";
        return o.str();
    }

    std::string serialize() const override {
        return "R|" + baseSerialize() + "|" + storageType + "|" + std::to_string(shelfLifeDays);
    }

    json toJson() const override {
        json j = FoodItem::toJson();
        j["storageType"] = storageType;
        j["shelfLifeDays"] = shelfLifeDays;
        return j;
    }
};

// =====================================================================
//  PreparedFood — cooked surplus left after serving hours
// =====================================================================
class PreparedFood : public FoodItem {
private:
    time_t cookedTime;
    double consumeWithinHours;

public:
    PreparedFood(const std::string& id, const std::string& name, double qty, const std::string& unit,
                 double price, const std::string& canteenId, time_t added,
                 time_t cookedTime, double consumeWithinHours)
        : FoodItem(id, name, qty, unit, price, canteenId, added), cookedTime(cookedTime) {
        if (!std::isfinite(consumeWithinHours) || consumeWithinHours <= 0) throw std::invalid_argument("Consume-within hours must be greater than zero");
        if (std::difftime(cookedTime, nowTs()) > 300) throw std::invalid_argument("Cooked time cannot be in the future");
        this->consumeWithinHours = consumeWithinHours;
    }

    // urgency = consumeWithinHours - hoursSinceCooked
    double getUrgencyScore() const override {
        return consumeWithinHours - hoursBetween(cookedTime, nowTs());
    }
    std::string getType() const override { return "PREPARED"; }

    std::string display() const override {
        std::ostringstream o;
        o << "[PREPARED] " << getId() << "  " << getName() << "  " << getQuantity() << " " << getUnit()
          << "  @ Rs." << getPrice() << "/" << getUnit() << "  | cooked " << fmtTime(cookedTime)
          << "  | " << round2(getUrgencyScore()) << " h left (" << urgencyLevel() << ")";
        return o.str();
    }

    std::string serialize() const override {
        std::ostringstream o;
        o << "P|" << baseSerialize() << '|' << static_cast<long long>(cookedTime) << '|' << consumeWithinHours;
        return o.str();
    }

    json toJson() const override {
        json j = FoodItem::toJson();
        j["cookedTime"] = fmtTime(cookedTime);
        j["consumeWithinHours"] = consumeWithinHours;
        return j;
    }
};
