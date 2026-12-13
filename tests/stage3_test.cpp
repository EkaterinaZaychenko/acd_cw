// stage3_test.cpp - Kruskal tests (stage 3): fixed cases 1-9,
// regression of Edge/DSU, and randomized cross-check vs brute force.
#include "Graph.h"
#include "MSTResult.h"
#include "DSU.h"
#include "Edge.h"

#include <algorithm>
#include <iostream>
#include <random>
#include <set>
#include <utility>
#include <vector>

using namespace kruskal;

static int g_checks = 0, g_failed = 0;
#define CHECK(cond) do { ++g_checks; if (!(cond)) { ++g_failed; \
    std::cout << "[FAIL] " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; } } while(false)

// Прогон одного фиксированного теста с печатью результата.
static void runCase(const char* name, const Graph& g,
    double expectedW, bool expectTree, int expectComp) {
    std::cout << "-- " << name << " --\n";
    const MSTResult r = g.kruskal();
    std::cout << r;
    CHECK(r.totalWeight == expectedW);
    CHECK(r.spansGraph == expectTree);
    CHECK(r.components == expectComp);
    CHECK(r.verify(g));
    CHECK(g.isConnected() == expectTree || g.vertexCount() == 0);
    std::cout << "\n";
}

static void fixedTests() {
    std::cout << "===== FIXED TESTS 1-9 =====\n\n";

    // 1. Одна вершина, нет рёбер.
    runCase("t1: single vertex", Graph(1), 0.0, true, 1);

    // 2. Две вершины, одно ребро.
    runCase("t2: two vertices",
        Graph(2, { Edge(0,1,4.0) }), 4.0, true, 1);

    // 3. Треугольник, все веса равны: MST не единственно, W фиксировано.
    runCase("t3: triangle, equal weights",
        Graph(3, { Edge(0,1,7), Edge(1,2,7), Edge(0,2,7) }), 14.0, true, 1);

    // 4. Классический пример из объяснения: W = 2+3+4 = 9.
    runCase("t4: classic n=4",
        Graph(4, { Edge(0,1,5), Edge(0,2,3), Edge(1,2,2),
                  Edge(1,3,6), Edge(2,3,4) }), 9.0, true, 1);

    // 5. Отрицательные и нулевые веса допустимы.
    runCase("t5: negative weights",
        Graph(4, { Edge(0,1,-5), Edge(1,2,-2), Edge(2,3,0),
                  Edge(0,3,4), Edge(0,2,-1) }), -7.0, true, 1);

    // 6. Несвязный граф: две компоненты -> лес.
    runCase("t6: disconnected (forest)",
        Graph(5, { Edge(0,1,1), Edge(1,2,2), Edge(3,4,3) }), 6.0, false, 2);

    // 7. Полный граф K6, веса 1..15.
    {
        std::vector<Edge> es;
        int w = 1;
        for (int u = 0; u < 6; ++u)
            for (int v = u + 1; v < 6; ++v)
                es.push_back(Edge(u, v, w++));
        runCase("t7: complete K6", Graph(6, es), 15.0, true, 1);
    }

    // 8. Вход уже является деревом: MST = сам граф.
    runCase("t8: input is a tree",
        Graph(4, { Edge(0,1,10), Edge(1,2,20), Edge(2,3,30) }), 60.0, true, 1);

    // 9. Звезда: единственное остовное дерево.
    runCase("t9: star",
        Graph(5, { Edge(0,1,3), Edge(0,2,1), Edge(0,3,4), Edge(0,4,2) }),
        10.0, true, 1);
}

static void constAndDeterminism() {
    std::cout << "===== CONST / DETERMINISM =====\n";
    Graph g(4, { Edge(0,1,5), Edge(0,2,3), Edge(1,2,2), Edge(1,3,6), Edge(2,3,4) });
    const auto before = g.edges();          // снимок исходного порядка

    const Graph& cg = g;                    // kruskal() вызывается у const-графа
    const MSTResult r1 = cg.kruskal();
    const MSTResult r2 = g.kruskal();

    CHECK(g.edges() == before);             // граф не изменён (порядок тот же)
    CHECK(r1.totalWeight == r2.totalWeight);
    CHECK(r1.treeEdges.size() == r2.treeEdges.size());
    bool same = true;
    for (std::size_t i = 0; i < r1.treeEdges.size(); ++i)
        if (!(r1.treeEdges[i] == r2.treeEdges[i])) same = false;
    CHECK(same);                            // детерминированность при равных весах

    // Равные веса: два прогона на треугольнике дают идентичный набор.
    Graph tri(3, { Edge(2,0,7), Edge(1,2,7), Edge(0,1,7) });
    const MSTResult a = tri.kruskal();
    const MSTResult b = tri.kruskal();
    CHECK(a.treeEdges.size() == 2);
    CHECK(a.treeEdges[0] == b.treeEdges[0] && a.treeEdges[1] == b.treeEdges[1]);
    std::cout << "ok\n\n";
}

// ---- Наивный эталон: перебор ВСЕХ подмножеств из n-1 рёбер ----
// Только для маленьких n! Сложность C(m, n-1) - экспоненциальная.
static double bruteMST(int n, const std::vector<Edge>& es) {
    if (n <= 1) return 0.0;
    double best = 1e300;
    const int m = static_cast<int>(es.size());
    const int need = n - 1;
    if (m < need) return 1e300;             // дерева не существует
    std::vector<int> idx(need);
    for (int i = 0; i < need; ++i) idx[i] = i;
    while (true) {
        DSU d(n);
        bool ok = true;
        double sum = 0.0;
        for (int i : idx) {
            if (!d.unite(es[i].u, es[i].v)) { ok = false; break; }
            sum += es[i].weight;
        }
        if (ok && d.components() == 1 && sum < best) best = sum;
        // следующая комбинация индексов
        int p = need - 1;
        while (p >= 0 && idx[p] == m - need + p) --p;
        if (p < 0) break;
        ++idx[p];
        for (int q = p + 1; q < need; ++q) idx[q] = idx[q - 1] + 1;
    }
    return best;
}

static void randomCrossCheck() {
    std::cout << "===== RANDOM CROSS-CHECK vs BRUTE FORCE =====\n";
    std::mt19937 rng(42);                   // фиксированный seed: воспроизводимо
    int graphs = 0;
    for (int iter = 0; iter < 300; ++iter) {
        const int n = 1 + static_cast<int>(rng() % 7);   // n = 1..7
        std::vector<Edge> es;
        const double density = (rng() % 3 == 0) ? 0.4 : (rng() % 2 ? 0.7 : 1.0);
        std::uniform_real_distribution<double> coin(0.0, 1.0);
        for (int u = 0; u < n; ++u)
            for (int v = u + 1; v < n; ++v)
                if (coin(rng) < density)
                    es.push_back(Edge(u, v, static_cast<int>(rng() % 19) - 9));
        Graph g(n, es);
        const MSTResult r = g.kruskal();
        CHECK(r.verify(g));
        if (r.spansGraph) {
            const double ref = bruteMST(n, es);
            CHECK(r.totalWeight == ref);
        }
        ++graphs;
    }
    std::cout << "checked " << graphs << " random graphs\n\n";
}

int main() {
    try {
        fixedTests();
        constAndDeterminism();
        randomCrossCheck();
    }
    catch (const std::exception& ex) {
        std::cout << "[EXCEPTION] " << ex.what() << "\n";
        return 2;
    }
    std::cout << "Checks: " << g_checks << ", failed: " << g_failed << "\n";
    if (g_failed == 0) std::cout << "ALL TESTS PASSED\n";
    return g_failed == 0 ? 0 : 1;
}