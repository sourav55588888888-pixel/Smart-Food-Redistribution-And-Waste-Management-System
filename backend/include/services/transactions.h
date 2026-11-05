#pragma once
#include "services/engine_log.h"
#include "domain/order.h"

class TransactionLog {
    Stack<Order> st;

public:
    void logTransaction(const Order& o, bool quiet = false) {
        st.push(o);
        if (!quiet)
            engineLog().add("Stack", "Pushed " + o.getOrderId() + " [" + o.getStatus() + "]; depth " +
                            std::to_string(st.size()));
    }

    std::vector<Order> getRecent(int n) const {
        std::vector<Order> out;
        st.forEach([&](const Order& o) { if (n < 0 || static_cast<int>(out.size()) < n) out.push_back(o); });
        return out;
    }

    Order* find(const std::string& orderId) {
        Order* found = nullptr;
        st.forEach([&](Order& o) { if (!found && o.getOrderId() == orderId) found = &o; });
        return found;
    }

    void updateStatus(const std::string& orderId, const std::string& next) {
        Order* o = find(orderId);
        if (!o) throw std::invalid_argument("Order " + orderId + " not found");
        o->advanceTo(next);
        engineLog().add("Stack", "Order " + orderId + " -> " + next);
    }

    std::vector<Order> historyFor(const std::string& ngoId) const {
        std::vector<Order> out;
        st.forEach([&](const Order& o) { if (o.getNgoId() == ngoId) out.push_back(o); });
        return out;
    }

    double confirmedQtyOn(const std::string& ngoId, const std::string& date) const {
        double total = 0;
        st.forEach([&](const Order& o) {
            if (o.getNgoId() == ngoId && o.countsAsSaved() && fmtDate(o.getTimestamp()) == date) total += o.getQuantity();
        });
        return total;
    }

    template <typename F> void forEach(F f) const { st.forEach(f); }
    int size() const { return st.size(); }
};
