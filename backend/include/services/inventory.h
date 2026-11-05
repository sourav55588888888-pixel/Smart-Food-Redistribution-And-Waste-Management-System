#pragma once
#include "services/engine_log.h"
#include "domain/food.h"

struct UrgencyLess {             // used by the min-heap: calls overloaded FoodItem::operator<
    bool operator()(FoodItem* a, FoodItem* b) const { return *a < *b; }
};

struct SortInfo {
    std::string algorithm;
    long long comparisons = 0;
    int searchSteps = 0;
    int beforeFilter = 0;
};

class InventoryManager {
    LinkedList<FoodItem*> items;
    MinHeap<FoodItem*, UrgencyLess> urgencyHeap;
    int nextId = 101;

public:
    ~InventoryManager() { items.forEach([](FoodItem* f) { delete f; }); }

    std::string generateId() { return "F" + std::to_string(nextId++); }
    void bumpId(const std::string& id) {
        try { int n = std::stoi(id.substr(1)); if (n >= nextId) nextId = n + 1; } catch (...) {}
    }

    void addFood(FoodItem* f, bool quiet = false) {
        items.pushBack(f);            // O(1) insert at tail of the linked list
        urgencyHeap.insert(f);        // O(log n) insert into the urgency min-heap
        bumpId(f->getId());
        if (!quiet)
            engineLog().add("LinkedList + MinHeap", "Inserted " + f->getId() + " (" + f->getName() +
                            "); list size " + std::to_string(items.size()) + ", heap top = " +
                            urgencyHeap.peek()->getId());
    }

    bool removeFood(std::string id) {   // by value: caller may pass a reference into the item being deleted
        FoodItem* removed = nullptr;
        bool ok = items.removeFirst([&](FoodItem* f) { return f->getId() == id; }, &removed);
        if (ok) {
            std::string nm = removed->getName();
            delete removed;
            rebuildHeap();
            engineLog().add("LinkedList", "Deleted node " + id + " (" + nm + "); list size " +
                            std::to_string(items.size()));
        }
        return ok;
    }

    FoodItem* findItem(const std::string& id) {
        FoodItem** p = items.find([&](FoodItem* f) { return f->getId() == id; });
        return p ? *p : nullptr;
    }

    // Urgency scores change with time, so the heap is rebuilt before it is read
    void rebuildHeap() {
        urgencyHeap.clear();
        items.forEach([&](FoodItem* f) { urgencyHeap.insert(f); });
    }

    // Top-k most urgent (non-expired) items using extractMin
    std::vector<FoodItem*> getMostUrgent(int k) {
        rebuildHeap();
        std::vector<FoodItem*> out;
        while (!urgencyHeap.empty() && static_cast<int>(out.size()) < k) {
            FoodItem* f = urgencyHeap.extractMin();
            if (!f->isExpired() && f->getQuantity() > 0) out.push_back(f);
        }
        rebuildHeap();
        return out;
    }

    // Copies the list into an array, applies filters, sorts (merge / quick sort)
    // and optionally keeps only items with price <= maxPrice (binary search).
    std::vector<FoodItem*> getSortedList(const std::string& sortBy, double maxPrice,
                                         const std::string& type, bool includeExpired, SortInfo& info) {
        int n = items.size();
        FoodItem** arr = new FoodItem*[n > 0 ? n : 1];
        int m = 0;
        items.forEach([&](FoodItem* f) {
            if (!type.empty() && f->getType() != type) return;
            if (!includeExpired && f->isExpired()) return;
            arr[m++] = f;
        });
        info.beforeFilter = m;

        auto byPrice = [](FoodItem* a, FoodItem* b) { return a->getPrice() < b->getPrice(); };
        auto byUrgency = [](FoodItem* a, FoodItem* b) { return *a < *b; };
        auto byName = [](FoodItem* a, FoodItem* b) { return a->getName() < b->getName(); };

        if (maxPrice >= 0) {
            info.comparisons += mergeSort(arr, m, byPrice);
            m = upperBound(arr, m, maxPrice, [](FoodItem* f) { return f->getPrice(); }, &info.searchSteps);
        }
        if (sortBy == "price") {
            if (maxPrice < 0) info.comparisons += mergeSort(arr, m, byPrice);
            info.algorithm = "Merge Sort (price)";
        } else if (sortBy == "name") {
            info.comparisons += quickSort(arr, m, byName);
            info.algorithm = "Quick Sort (name)";
        } else {
            info.comparisons += mergeSort(arr, m, byUrgency);
            info.algorithm = "Merge Sort (urgency)";
        }
        std::vector<FoodItem*> out(arr, arr + m);
        delete[] arr;
        return out;
    }

    // Binary search by ID on an ID-sorted copy of the list
    FoodItem* binaryFindById(const std::string& id, int& steps) {
        int n = items.size();
        if (n == 0) { steps = 0; return nullptr; }
        FoodItem** arr = new FoodItem*[n];
        int m = 0;
        items.forEach([&](FoodItem* f) { arr[m++] = f; });
        mergeSort(arr, m, [](FoodItem* a, FoodItem* b) { return a->getId() < b->getId(); });
        int idx = binarySearch(arr, m, id, [](FoodItem* f) { return f->getId(); }, &steps);
        FoodItem* res = idx >= 0 ? arr[idx] : nullptr;
        delete[] arr;
        return res;
    }

    template <typename F> void forEach(F f) { items.forEach(f); }
    int size() const { return items.size(); }
    int heapSize() const { return urgencyHeap.size(); }
};
