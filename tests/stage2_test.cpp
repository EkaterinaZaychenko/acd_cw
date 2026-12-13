// stage2_test.cpp - mini-tests for class Graph (stage 2).
#include "Graph.h"
#include "Edge.h"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace kruskal;

static int g_checks = 0, g_failed = 0;
#define CHECK(cond) do { ++g_checks; if (!(cond)) { ++g_failed; \
    std::cout << "[FAIL] " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; } } while(false)

template <typename Ex, typename F>
static bool throws(F&& f) {
    try { f(); return false; }
    catch (const Ex&) { return true; }
    catch (...) { return false; }
}

static void testConstructors() {
    std::cout << "== constructors ==\n";
    Graph g0;
    CHECK(g0.vertexCount() == 0 && g0.edgeCount() == 0 && g0.empty());

    Graph g5(5);
    CHECK(g5.vertexCount() == 5 && g5.edgeCount() == 0);

    CHECK(throws<std::invalid_argument>([] { Graph bad(-1); }));

    std::vector<Edge> es{ { 0,1,2 },{ 1,2,3 },{ 2,3,4 } };
    Graph g(4, es);
    CHECK(g.vertexCount() == 4 && g.edgeCount() == 3);

    // петли запрещены
    CHECK(throws<std::invalid_argument>([] { Graph(3, { { 0,0,1 } }); }));
    // выход за диапазон
    CHECK(throws<std::out_of_range>([] { Graph(3, { { 0,3,1 } }); }));
    // кратные рёбра запрещены
    CHECK(throws<std::invalid_argument>([] { Graph(3, { { 0,1,1 },{ 1,0,2 } }); }));
}

static void testAddEdge() {
    std::cout << "== addEdge / validation ==\n";
    Graph g(4);
    (void)0;
    // предыдущая строка должна была бросить; проверим аккуратно:
    Graph g2(4);
    g2.addEdge(0, 1, 5.0);
    CHECK(throws<std::invalid_argument>([&] { g2.addEdge(1, 0, 9.0); }));
    CHECK(throws<std::invalid_argument>([&] { g2.addEdge(2, 2, 1.0); })); // петля
    CHECK(throws<std::out_of_range>([&] { g2.addEdge(0, 4, 1.0); })); // вне диапазона
    CHECK(g2.edgeCount() == 1);
}

static void testCopyMove() {
    std::cout << "== copy / move semantics ==\n";
    Graph a(4);
    a.addEdge(0, 1, 1.0);
    a.addEdge(2, 3, 2.0);

    // копирование: независимые объекты
    Graph b(a);
    CHECK(b.vertexCount() == 4 && b.edgeCount() == 2);
    CHECK(b.edges()[0] == Edge(0, 1, 1.0));
    b.addEdge(1, 2, 3.0);           // меняем копию
    CHECK(a.edgeCount() == 2);      // оригинал не затронут
    CHECK(b.edgeCount() == 3);

    // копирующее присваивание + самоприсваивание
    Graph c(2);
    c = a;
    CHECK(c.edgeCount() == 2);
    c = c;                          // самоприсваивание не должно ломать
    CHECK(c.edgeCount() == 2);

    // перемещение: источник становится валидным пустым
    Graph d(std::move(a));
    CHECK(d.edgeCount() == 2 && d.vertexCount() == 4);
    CHECK(a.edgeCount() == 0 && a.vertexCount() == 0);  // moved-from

    // перемещающее присваивание
    Graph e(1);
    e = std::move(d);
    CHECK(e.edgeCount() == 2);
    CHECK(d.edgeCount() == 0);
    e = std::move(e);               // самоперемещение
    CHECK(e.edgeCount() == 2 || e.edgeCount() == 0); // допустимо любое валидное состояние
}

static void testObserversAndOutput() {
    std::cout << "== observers / output ==\n";
    Graph g(3);
    g.addEdge(0, 1, 1.5);
    g.addEdge(1, 2, 2.5);
    CHECK(!g.empty());
    g.clear();
    CHECK(g.empty() && g.edgeCount() == 0 && g.vertexCount() == 3);

    Graph h(2);
    h.addEdge(0, 1, 7.0);
    std::ostringstream oss;
    oss << h;
    const std::string s = oss.str();
    CHECK(s.find("n=2") != std::string::npos);
    CHECK(s.find("m=1") != std::string::npos);

    std::cout << "memoryBytes(sample) = " << h.memoryBytes() << "\n";
    CHECK(Graph::edgeMemoryBytes() == 16);
}

int main() {
    try {
        testConstructors();
        testAddEdge();
        testCopyMove();
        testObserversAndOutput();
    }
    catch (const std::exception& ex) {
        std::cout << "[EXCEPTION] " << ex.what() << "\n";
        return 2;
    }
    std::cout << "\nChecks: " << g_checks << ", failed: " << g_failed << "\n";
    if (g_failed == 0) std::cout << "ALL TESTS PASSED\n";
    return g_failed == 0 ? 0 : 1;
}