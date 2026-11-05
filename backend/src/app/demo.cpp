#include "app/application.h"

int runDemo(App& app) {
    std::cout << "\n=== Inventory (LinkedList, printed with overloaded operator<<) ===\n";
    app.inventory.forEach([](FoodItem* f) { std::cout << *f << "\n"; });

    std::cout << "\n=== Top 3 most urgent (MinHeap extractMin) ===\n";
    for (FoodItem* f : app.inventory.getMostUrgent(3)) std::cout << *f << "\n";

    std::cout << "\n=== Hash lookup N103 ===\n";
    if (NGO* n = app.ngos.findNGO("N103"))
        std::cout << n->getName() << "  (bucket " << app.ngos.bucketOf("N103") << ")\n";

    std::cout << "\n=== Nearest NGOs from canteen (Dijkstra) ===\n";
    auto r = app.graph.dijkstra("CANTEEN");
    for (const NGO& n : app.ngos.all()) {
        int idx = app.graph.indexOf(n.getId());
        if (idx < 0) continue;
        std::cout << n.getId() << " " << n.getName() << " : " << r.dist[idx] << " km  via ";
        for (auto& s : app.graph.pathTo(r, idx)) std::cout << s << " ";
        std::cout << "\n";
    }

    std::cout << "\n=== Prediction (7-day moving average) ===\n";
    std::cout << "RAW tomorrow      : " << round2(app.prediction.predictNextDay("RAW")) << " kg\n";
    std::cout << "PREPARED tomorrow : " << round2(app.prediction.predictNextDay("PREPARED")) << " kg\n";
    std::cout << "\n(demo mode does not save changes)\n";
    return 0;
}
