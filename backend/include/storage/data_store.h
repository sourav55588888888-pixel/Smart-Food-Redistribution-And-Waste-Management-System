#pragma once
#include <fstream>
#include <functional>
#include "services/matching.h"
#include "services/prediction.h"

class DataStore {
    std::string dir;

    std::string path(const std::string& f) const { return dir + "/" + f; }

    template <typename F>
    bool readLines(const std::string& file, F f) const {
        std::ifstream in(path(file));
        if (!in) return false;
        std::string line;
        while (std::getline(in, line)) {
            line = trim(line);
            if (line.empty() || line[0] == '#') continue;
            try { f(line); }
            catch (const std::exception& e) { std::cerr << "  skipped bad line in " << file << ": " << e.what() << "\n"; }
        }
        return true;
    }

public:
    explicit DataStore(const std::string& dataDir) : dir(dataDir) {}

    bool exists(const std::string& file) const { std::ifstream in(path(file)); return static_cast<bool>(in); }

    // ---------- save ----------
    void saveFoods(InventoryManager& inv) const {
        std::ofstream out(path("foods.txt"));
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out << "# type|id|name|qty|unit|price|canteenId|dateAdded|(raw: storage|shelfLifeDays) (prepared: cookedTime|consumeWithinHours)\n";
        inv.forEach([&](FoodItem* f) { out << f->serialize() << "\n"; });
    }
    void saveNGOs(NGOManager& ngos) const {
        std::ofstream out(path("ngos.txt"));
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out << "# ngoId|name|contact|address|capacityPerDayKg\n";
        for (const NGO& n : ngos.all()) out << n.serialize() << "\n";
    }
    void saveTransactions(const TransactionLog& log) const {
        std::vector<Order> topFirst = log.getRecent(-1);
        std::ofstream out(path("transactions.txt"));
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out << "# oldest first (bottom of stack) -> newest last (top of stack)\n";
        for (auto it = topFirst.rbegin(); it != topFirst.rend(); ++it) out << it->serialize() << "\n";
    }
    void savePending(const OrderQueue& q) const {
        std::ofstream out(path("pending_orders.txt"));
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out << "# front of queue first\n";
        for (const Order& o : q.snapshot()) out << o.serialize() << "\n";
    }
    void saveHistory(PredictionEngine& pred) const {
        std::ofstream out(path("waste_history.txt"));
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out << "# category|date|leftoverQty\n";
        pred.forEachRecord([&](const std::string& cat, const DayRecord& r) { out << cat << '|' << r.date << '|' << r.qty << "\n"; });
    }
    void saveGraph(const Graph& g) const {
        std::ofstream out(path("graph.txt"));
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out << "# nodeA|nodeB|distanceKm\n";
        g.forEachEdge([&](const std::string& a, const std::string& b, double w) { out << a << '|' << b << '|' << w << "\n"; });
    }

    // ---------- load ----------
    void loadFoods(InventoryManager& inv) const {
        readLines("foods.txt", [&](const std::string& line) {
            auto p = split(line);
            if (p.size() < 10) throw std::runtime_error("too few fields");
            time_t added = static_cast<time_t>(std::stoll(p[7]));
            FoodItem* f = nullptr;
            if (p[0] == "R")
                f = new RawFood(p[1], p[2], std::stod(p[3]), p[4], std::stod(p[5]), p[6], added, p[8], std::stoi(p[9]));
            else if (p[0] == "P")
                f = new PreparedFood(p[1], p[2], std::stod(p[3]), p[4], std::stod(p[5]), p[6], added,
                                     static_cast<time_t>(std::stoll(p[8])), std::stod(p[9]));
            else throw std::runtime_error("Unknown food record type");
            inv.addFood(f, true);
        });
    }
    void loadNGOs(NGOManager& ngos) const {
        readLines("ngos.txt", [&](const std::string& line) { ngos.registerNGO(NGO::deserialize(line), true); });
    }
    void loadTransactions(TransactionLog& log, OrderQueue& q) const {
        readLines("transactions.txt", [&](const std::string& line) {
            Order o = Order::deserialize(line);
            q.bumpId(o.getOrderId());
            log.logTransaction(o, true);
        });
    }
    void loadPending(OrderQueue& q) const {
        readLines("pending_orders.txt", [&](const std::string& line) { q.enqueueOrder(Order::deserialize(line), true); });
    }
    void loadHistory(PredictionEngine& pred) const {
        readLines("waste_history.txt", [&](const std::string& line) {
            auto p = split(line);
            if (p.size() < 3) throw std::runtime_error("too few fields");
            pred.recordDailyWaste(p[0], p[1], std::stod(p[2]), true);
        });
    }
    void loadGraph(Graph& g) const {
        readLines("graph.txt", [&](const std::string& line) {
            auto p = split(line);
            if (p.size() < 3) throw std::runtime_error("too few fields");
            g.addEdge(p[0], p[1], std::stod(p[2]));
        });
    }
};
