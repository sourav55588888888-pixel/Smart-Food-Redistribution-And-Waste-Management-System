#pragma once
#include "domain/food.h"

class InventoryManager;

class Canteen {
private:
    std::string canteenId, name, location;

public:
    Canteen(const std::string& id, const std::string& name, const std::string& location)
        : canteenId(id), name(name), location(location) {}

    void addFoodItem(InventoryManager& inv, FoodItem* item);            // defined in managers.h
    bool removeFoodItem(InventoryManager& inv, const std::string& id);   // defined in managers.h

    const std::string& getId() const { return canteenId; }
    json toJson() const { return json{{"canteenId", canteenId}, {"name", name}, {"location", location}}; }
};
