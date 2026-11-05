#include "domain/canteen.h"
#include "services/inventory.h"
#include "domain/ngo.h"
#include "services/transactions.h"

std::vector<Order> NGO::viewHistory(const TransactionLog& log) const { return log.historyFor(ngoId); }

void Canteen::addFoodItem(InventoryManager& inv, FoodItem* item) { inv.addFood(item); }
bool Canteen::removeFoodItem(InventoryManager& inv, const std::string& id) { return inv.removeFood(id); }
