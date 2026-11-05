#pragma once
#include <mutex>
#include "domain/canteen.h"
#include "storage/data_store.h"

struct App {
    std::mutex mutex; // Serializes API access to the in-memory engine and persistence.
    Canteen canteen{"C01", "Main Campus Canteen", "Block A, Ground Floor"};
    InventoryManager inventory;
    NGOManager ngos;
    OrderQueue queue;
    TransactionLog log;
    PredictionEngine prediction;
    Graph graph;
    DataStore store;
    MatchingEngine engine{inventory, ngos, queue, log};

    explicit App(const std::string& dataDir) : store(dataDir) {}

    void saveAll() {
        store.saveFoods(inventory);
        store.saveNGOs(ngos);
        store.saveTransactions(log);
        store.savePending(queue);
        store.saveHistory(prediction);
        store.saveGraph(graph);
    }

    void loadAll() {
        store.loadNGOs(ngos);
        store.loadFoods(inventory);
        store.loadTransactions(log, queue);
        store.loadPending(queue);
        store.loadHistory(prediction);
        store.loadGraph(graph);
    }

    // First run: create realistic sample data relative to "now"
    void seed();

};
