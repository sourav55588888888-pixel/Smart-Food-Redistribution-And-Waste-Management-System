#pragma once
#include "services/inventory.h"
#include "services/ngos.h"
#include "services/order_queue.h"
#include "services/transactions.h"

class MatchingEngine {
    InventoryManager& inv;
    NGOManager& ngos;
    OrderQueue& queue;
    TransactionLog& log;

public:
    MatchingEngine(InventoryManager& i, NGOManager& n, OrderQueue& q, TransactionLog& l)
        : inv(i), ngos(n), queue(q), log(l) {}

    // Confirms the order if every rule passes, otherwise rejects with a reason
    void matchOrder(Order& o) {
        NGO* ngo = ngos.findNGO(o.getNgoId());                        // O(1) hash lookup
        FoodItem* item = inv.findItem(o.getFoodItemId());
        double qty = o.getQuantity();

        if (!ngo) { o.reject("Unknown NGO ID"); return; }
        if (!item) { o.reject("Item no longer available (fully claimed or removed)"); return; }
        if (item->isExpired()) { o.reject("Item has expired"); return; }
        if (item->getQuantity() + 1e-9 < qty) {
            o.reject("Insufficient stock: requested " + num(qty) + ", available " + num(item->getQuantity()));
            return;
        }
        double usedToday = log.confirmedQtyOn(ngo->getId(), fmtDate(nowTs()));
        if (usedToday + qty > ngo->getCapacity() + 1e-9) {
            o.reject("Exceeds NGO daily capacity (" + num(usedToday) + " of " + num(ngo->getCapacity()) + " used)");
            return;
        }

        item->setQuantity(item->getQuantity() - qty);
        o.setAmount(qty * item->getPrice());
        o.confirm();
        if (item->getQuantity() <= 1e-9) inv.removeFood(item->getId());   // fully claimed -> delete node
    }

    std::vector<Order> processQueue() {
        std::vector<Order> processed;
        while (!queue.empty()) {
            Order o = queue.dequeueOrder();
            matchOrder(o);
            engineLog().add("MatchingEngine", "Dequeued " + o.getOrderId() + " -> " + o.getStatus());
            log.logTransaction(o);
            processed.push_back(o);
        }
        return processed;
    }
};
