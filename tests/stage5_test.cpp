// stage5_test.cpp - Generator tests (stage 5): validity, connectivity,
// reproducibility, special shapes, large-graph smoke test.
#include "Generator.h"
#include "Graph.h"
#include "MSTResult.h"
#include "DSU.h"

#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace kruskal;

static int g_checks = 0, g_failed = 0;
#define CHECK(cond) do { ++g_checks; if (!(cond)) { ++g_failed; \
    std::cout << "[FAIL] " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; } } while(false)

// Структурная валидность: нет петель, дублей, вершины в диапазоне.
static bool structurallyValid(const Graph& g) {
    std::set<std::pair<int, int>> seen;
    for (const auto& e : g.edges()) {
        if (e.u == e.v) return false;
        if (e.u < 0 || e.u >= g.vertexCount()) return false;
        if (e.v < 0 || e.v >= g.vertexCount()) return false;
        const int lo = e.u < e.v ? e.u : e.v, hi = e.u < e.v ? e.v : e.u;
        if (!seen.insert({ lo, hi }).second) return false;
    }
    return true;
}

static void testRandomGrid() {
    std::cout << "== random graphs: validity + connectivity + MST verify ==\n";
    int cases = 0;
    for (unsigned seed = 1; seed <= 30; ++seed) {
        GenParams p;
        p.seed = seed;
        p.n = 2 + static_cast<int>(seed * 7 % 58);          // n = 2..59
        const int maxM = p.n * (p.n - 1) / 2;
        p.m = (p.n - 1) + static_cast<int>(seed * 13 % static_cast<unsigned>(maxM - p.n + 2));
        p.connected = true;
        p.wMin = -100; p.wMax = 100;

        const Graph g = generate(p);
        CHECK(g.vertexCount() == p.n);
        CHECK(g.edgeCount() == p.m);
        CHECK(structurallyValid(g));
        CHECK(g.isConnected());

        const MSTResult r = g.kruskal();
        CHECK(r.spansGraph);
        CHECK(r.verify(g));
        ++cases;
    }
    std::cout << cases << " connected random graphs OK\n\n";
}

static void testReproducibility() {
    std::cout << "== reproducibility (fixed seed) ==\n";
    GenParams p; p.n = 50; p.m = 200; p.seed = 42; p.wMin = -9; p.wMax = 9;
    const Graph a = generate(p);
    const Graph b = generate(p);
    CHECK(a.edges() == b.edges());              // тот же seed -> тот же граф
    p.seed = 43;
    const Graph c = generate(p);
    CHECK(!(a.edges() == c.edges()));           // другой seed -> другой граф
    std::cout << "ok\n\n";
}

static void testSpecialShapes() {
    std::cout << "== special shapes ==\n";

    const Graph star = genStar(10, 1);
    CHECK(star.edgeCount() == 9 && star.isConnected());
    CHECK(star.kruskal().treeEdges.size() == 9);   // звезда: MST = все рёбра
    CHECK(star.kruskal().verify(star));

    const Graph path = genPath(10, 1);
    CHECK(path.edgeCount() == 9 && path.isConnected());
    CHECK(path.kruskal().verify(path));

    const Graph full = genComplete(8, 5);
    CHECK(full.edgeCount() == 28);
    CHECK(full.kruskal().verify(full));

    const Graph eq = genEqualWeights(6, 7.0);
    const MSTResult re = eq.kruskal();
    CHECK(re.totalWeight == 35.0);              // 5 рёбер по 7
    CHECK(re.verify(eq));

    const Graph disc = genDisconnected({ 4, 3, 5 }, 9);
    CHECK(disc.vertexCount() == 12);
    CHECK(!disc.isConnected());
    const MSTResult rd = disc.kruskal();
    CHECK(!rd.spansGraph && rd.components == 3);
    CHECK(rd.verify(disc));
    std::cout << "ok\n\n";
}

static void testParamValidation() {
    std::cout << "== parameter validation ==\n";
    auto throwsIA = [](auto f) {
        try { f(); return false; }
        catch (const std::invalid_argument&) { return true; }
        catch (...) { return false; }
        };
    CHECK(throwsIA([] { GenParams p; p.n = 0; generate(p); }));
    CHECK(throwsIA([] { GenParams p; p.n = 5; p.m = 100; generate(p); }));
    CHECK(throwsIA([] { GenParams p; p.n = 5; p.m = 2; p.connected = true; generate(p); }));
    CHECK(throwsIA([] { GenParams p; p.wMin = 10; p.wMax = 1; generate(p); }));
    CHECK(throwsIA([] { genDisconnected({ 5 }, 1); }));
    std::cout << "ok\n\n";
}

static void testLargeSmoke() {
    std::cout << "== large graph smoke test (n=100000, m=500000) ==\n";
    GenParams p;
    p.n = 100000; p.m = 500000;
    p.wMin = -1000; p.wMax = 1000;
    p.seed = 42;

    const Graph g = generate(p);
    CHECK(g.edgeCount() == 500000);
    CHECK(g.isConnected());

    const MSTResult r = g.kruskal();
    CHECK(r.spansGraph);
    CHECK(r.treeEdges.size() == 99999);

    // Быстрая проверка вместо r.verify(g) (verify был бы O(n*m) и завис бы).
    DSU d(p.n);
    bool acyclic = true;
    for (const auto& e : r.treeEdges)
        if (!d.unite(e.u, e.v)) { acyclic = false; break; }
    CHECK(acyclic);
    CHECK(d.components() == 1);

    std::cout << "W=" << r.totalWeight
        << ", examined=" << r.examined
        << ", rejected=" << r.rejected
        << ", memory~" << g.memoryBytes() / (1024 * 1024) << " MB\n\n";
}

int main() {
    std::cout << "[stage5 v1]\n\n";
    try {
        testRandomGrid();
        testReproducibility();
        testSpecialShapes();
        testParamValidation();
        testLargeSmoke();
    }
    catch (const std::exception& ex) {
        std::cout << "[EXCEPTION] " << ex.what() << "\n";
        return 2;
    }
    std::cout << "Checks: " << g_checks << ", failed: " << g_failed << "\n";
    if (g_failed == 0) std::cout << "ALL TESTS PASSED\n";
    return g_failed == 0 ? 0 : 1;
}