#pragma once
#include "domain/food.h"
#include "domain/order.h"

class TransactionLog;

class NGO {
private:
    std::string ngoId, name, contactNumber, address;
    double capacityPerDay = 0;   // kg the NGO can collect & distribute per day

public:
    NGO() = default;
    NGO(const std::string& id, const std::string& name, const std::string& contact,
        const std::string& address, double capacityPerDay)
        : ngoId(id) {
        if (trim(name).empty()) throw std::invalid_argument("NGO name cannot be empty");
        std::string digits;
        for (char c : contact) if (isdigit(static_cast<unsigned char>(c))) digits += c;
        if (digits.size() != 10) throw std::invalid_argument("Contact number must have 10 digits");
        if (!std::isfinite(capacityPerDay) || capacityPerDay <= 0) throw std::invalid_argument("Daily capacity must be greater than zero");
        this->name = clean(name);
        this->contactNumber = digits;
        this->address = clean(address);
        this->capacityPerDay = capacityPerDay;
    }

    // Creates a purchase request for an item (validated, not yet confirmed)
    Order placeOrder(const std::string& orderId, const FoodItem& item, double qty) const {
        if (!std::isfinite(qty) || qty <= 0) throw std::invalid_argument("Requested quantity must be greater than zero");
        return Order(orderId, item.getId(), item.getName(), item.getType(), ngoId, name,
                     qty, item.getUnit(), qty * item.getPrice());
    }

    std::vector<Order> viewHistory(const TransactionLog& log) const;   // defined in domain/relationships.cpp

    const std::string& getId() const { return ngoId; }
    const std::string& getName() const { return name; }
    const std::string& getContact() const { return contactNumber; }
    const std::string& getAddress() const { return address; }
    double getCapacity() const { return capacityPerDay; }

    json toJson() const {
        return json{{"ngoId", ngoId}, {"name", name}, {"contactNumber", contactNumber},
                    {"address", address}, {"capacityPerDay", capacityPerDay}};
    }
    std::string serialize() const {
        std::ostringstream o;
        o << ngoId << '|' << name << '|' << contactNumber << '|' << address << '|' << capacityPerDay;
        return o.str();
    }
    static NGO deserialize(const std::string& line) {
        auto p = split(line);
        if (p.size() < 5) throw std::runtime_error("Corrupt NGO record: " + line);
        return NGO(p[0], p[1], p[2], p[3], std::stod(p[4]));
    }
};
