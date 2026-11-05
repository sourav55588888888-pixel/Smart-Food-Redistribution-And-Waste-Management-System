#pragma once
#include "services/engine_log.h"
#include "domain/ngo.h"

class NGOManager {
    HashTable<NGO> table{31};
    int nextId = 101;

public:
    std::string generateId() { return "N" + std::to_string(nextId++); }

    NGO& registerNGO(const NGO& ngo, bool quiet = false) {
        if (!table.insert(ngo.getId(), ngo)) throw std::invalid_argument("NGO ID " + ngo.getId() + " already exists");
        try { int n = std::stoi(ngo.getId().substr(1)); if (n >= nextId) nextId = n + 1; } catch (...) {}
        if (!quiet)
            engineLog().add("HashTable", "Registered " + ngo.getId() + " -> bucket " +
                            std::to_string(table.bucketOf(ngo.getId())) + " (chain length " +
                            std::to_string(table.chainLength(table.bucketOf(ngo.getId()))) + ")");
        return *table.find(ngo.getId());
    }

    NGO* findNGO(const std::string& id) { return table.find(id); }
    int bucketOf(const std::string& id) const { return table.bucketOf(id); }

    std::vector<NGO> all() {
        std::vector<NGO> out;
        table.forEach([&](const std::string&, NGO& n) { out.push_back(n); });
        // sort by ID for a stable display order (quick sort on a raw array)
        int m = static_cast<int>(out.size());
        NGO* arr = new NGO[m > 0 ? m : 1];
        for (int i = 0; i < m; i++) arr[i] = out[i];
        quickSort(arr, m, [](const NGO& a, const NGO& b) { return a.getId() < b.getId(); });
        for (int i = 0; i < m; i++) out[i] = arr[i];
        delete[] arr;
        return out;
    }
    int size() const { return table.size(); }
    int buckets() const { return table.buckets_(); }
};
