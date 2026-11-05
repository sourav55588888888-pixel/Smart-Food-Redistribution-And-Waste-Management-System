#pragma once
#include "services/engine_log.h"
#include "domain/order.h"

class OrderQueue {
    Queue<Order> q;
    int nextId = 1001;

public:
    std::string generateId() { return "O" + std::to_string(nextId++); }
    void bumpId(const std::string& id) {
        try { int n = std::stoi(id.substr(1)); if (n >= nextId) nextId = n + 1; } catch (...) {}
    }

    void enqueueOrder(const Order& o, bool quiet = false) {
        q.enqueue(o);
        bumpId(o.getOrderId());
        if (!quiet)
            engineLog().add("Queue", "Enqueued " + o.getOrderId() + " from " + o.getNgoId() +
                            " at position " + std::to_string(q.size()));
    }
    Order dequeueOrder() { return q.dequeue(); }

    std::vector<Order> snapshot() const {
        std::vector<Order> out;
        q.forEach([&](const Order& o) { out.push_back(o); });
        return out;
    }
    bool empty() const { return q.empty(); }
    int size() const { return q.size(); }
};
