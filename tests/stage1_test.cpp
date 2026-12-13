// stage1_test.cpp - mini-tests for Edge and DSU (stage 1).
#include "Edge.h"
#include "DSU.h"

#include <algorithm>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

using namespace kruskal;

static int g_checks = 0;
static int g_failed = 0;

#define CHECK(cond)                                                        \
    do {                                                                   \
        ++g_checks;                                                        \
        if (!(cond)) {                                                     \
            ++g_failed;                                                    \
            std::cout << "[FAIL] " << __FILE__ << ":" << __LINE__          \
                      << "  " #cond "\n";                                  \
        }                                                                  \
    } while (false)

// ---------- Edge ----------
static void testEdge() {
    std::cout << "== Edge ==\n";

    // equality as unordered pair
    CHECK(Edge(1, 2, 5.0) == Edge(2, 1, 5.0));
    CHECK(Edge(1, 2, 5.0) != Edge(1, 2, 6.0));
    CHECK(Edge(1, 2, 5.0) != Edge(1, 3, 5.0));

    // strict weak ordering: !(a<b) && !(b<a) <=> a==b
    Edge a{ 1, 2, 5.0 }, b{ 2, 1, 5.0 };
    CHECK(!(a < b) && !(b < a));

    // sort by weight, deterministic tie-break
    std::vector<Edge> v{ { 0,1,5 },{ 0,2,3 },{ 1,2,2 },{ 1,3,6 },{ 2,3,4 } };
    std::sort(v.begin(), v.end());
    CHECK(v[0].weight == 2 && v[1].weight == 3 && v[2].weight == 4);
    CHECK(v[3].weight == 5 && v[4].weight == 6);

    // equal weights -> order by (min endpoint, max endpoint), stable across runs
    std::vector<Edge> t{ { 2,3,7 },{ 0,2,7 },{ 1,2,7 },{ 0,1,7 } };
    std::sort(t.begin(), t.end());
    CHECK((t[0] == Edge(0, 1, 7)));
    CHECK((t[1] == Edge(0, 2, 7)));
    CHECK((t[2] == Edge(1, 2, 7)));
    CHECK((t[3] == Edge(2, 3, 7)));

    // reversed endpoints must not change sort position
    std::vector<Edge> r{ { 3,2,7 },{ 2,0,7 },{ 2,1,7 },{ 1,0,7 } };
    std::sort(r.begin(), r.end());
    for (int i = 0; i < 4; ++i) CHECK(t[i] == r[i]);

    // negative and zero weights are legal
    std::vector<Edge> neg{ { 0,1,-5 },{ 1,2,0 },{ 2,3,-10 } };
    std::sort(neg.begin(), neg.end());
    CHECK(neg[0].weight == -10 && neg[1].weight == -5 && neg[2].weight == 0);

    // hash consistency: equal edges -> equal hashes
    std::hash<Edge> h;
    CHECK(h(Edge(4, 9, 1.5)) == h(Edge(9, 4, 2.5)));

    std::cout << "sizeof(Edge) = " << Edge::memoryBytes() << " bytes\n";
}

// ---------- DSU ----------
static void testDSU() {
    std::cout << "== DSU ==\n";

    DSU d(5);
    CHECK(d.size() == 5);
    CHECK(d.components() == 5);
    for (int i = 0; i < 5; ++i) CHECK(d.find(i) == i);

    CHECK(d.unite(0, 1) == true);
    CHECK(d.components() == 4);
    CHECK(d.connected(0, 1));
    CHECK(d.unite(1, 0) == false);      // cycle detection
    CHECK(d.components() == 4);         // unchanged on failed unite

    CHECK(d.unite(2, 3) == true);
    CHECK(d.unite(1, 3) == true);       // merge {0,1} with {2,3}
    CHECK(d.components() == 2);
    CHECK(d.connected(0, 3));
    CHECK(!d.connected(0, 4));

    CHECK(d.unite(4, 2) == true);
    CHECK(d.components() == 1);

    d.reset();
    CHECK(d.components() == 5);
    CHECK(!d.connected(0, 1));

    // exceptions
    bool threw = false;
    try { DSU bad(-1); }
    catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);

    threw = false;
    try { d.find(5); }
    catch (const std::out_of_range&) { threw = true; }
    CHECK(threw);

    threw = false;
    try { d.unite(-1, 0); }
    catch (const std::out_of_range&) { threw = true; }
    CHECK(threw);

    // move semantics work
    DSU moved(std::move(d));
    CHECK(moved.size() == 5);
    CHECK(moved.components() == 5);

    // copy is blocked at compile time (uncomment to verify):
    // DSU copy(moved);   // <- must NOT compile
}

// ---------- DSU stress: cross-check against naive connectivity ----------
static void testDSUStress() {
    std::cout << "== DSU stress (vs naive) ==\n";
    std::mt19937 rng(42);               // fixed seed -> reproducible on both machines
    const int N = 200;
    DSU d(N);
    std::vector<std::vector<bool>> adj(N, std::vector<bool>(N, false));

    for (int step = 0; step < 1000; ++step) {
        const int a = static_cast<int>(rng() % N);
        const int b = static_cast<int>(rng() % N);
        const bool naiveConnected = adj[a][b] || a == b;
        // naive check via BFS-free flood using adjacency transitive closure is slow;
        // instead verify AFTER unite using full naive scan:
        const bool wasConn = d.connected(a, b);
        const bool united = d.unite(a, b);
        CHECK(united == !wasConn);
        // update naive closure
        if (united) {
            // merge rows: everything connected to a becomes connected to b's set
            std::vector<int> setA, setB;
            for (int i = 0; i < N; ++i) {
                if (adj[a][i] || i == a) setA.push_back(i);
                if (adj[b][i] || i == b) setB.push_back(i);
            }
            for (int i : setA) for (int j : setB) { adj[i][j] = adj[j][i] = true; }
            for (int i : setA) adj[i][i] = true;
            for (int i : setB) adj[i][i] = true;
        }
        (void)naiveConnected;
        // spot-check agreement of DSU vs naive matrix on random pairs
        const int p = static_cast<int>(rng() % N);
        const int q = static_cast<int>(rng() % N);
        CHECK(d.connected(p, q) == (adj[p][q] || p == q));
    }
    // components count vs naive
    std::vector<bool> seen(N, false);
    int naiveComp = 0;
    for (int i = 0; i < N; ++i) {
        if (seen[i]) continue;
        ++naiveComp;
        for (int j = 0; j < N; ++j)
            if (adj[i][j] || i == j) seen[j] = true;
    }
    CHECK(d.components() == naiveComp);
}

int main() {
    try {
        testEdge();
        testDSU();
        testDSUStress();
    }
    catch (const std::exception& ex) {
        std::cout << "[EXCEPTION] " << ex.what() << "\n";
        return 2;
    }
    std::cout << "\nChecks: " << g_checks << ", failed: " << g_failed << "\n";
    if (g_failed == 0) std::cout << "ALL TESTS PASSED\n";
    return g_failed == 0 ? 0 : 1;
}