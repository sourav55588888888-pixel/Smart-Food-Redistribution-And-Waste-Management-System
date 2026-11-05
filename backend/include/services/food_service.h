#pragma once
#include "app/application.h"

struct FoodInput {
    std::string type, name, unit, storageType;
    double quantity, price, cookedHoursAgo, consumeWithinHours;
    int shelfLifeDays;
};
json addFood(App& app, const FoodInput& input);
