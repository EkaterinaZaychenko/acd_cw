// stage6_test.cpp - Timer + benchmark (stage 6): empirical O(m log m) confirmation.
#include "Generator.h"
#include "Graph.h"
#include "MSTResult.h"
#include "Timer.h"

#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using namespace kruskal;

static int g_checks = 0, g_failed = 0;
#define CHECK(cond) do { ++g_checks; if (!(cond)) { ++g_failed; \
    std::cout << "[FAIL] " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; } } while(false)

// Бенчмарк одной точки: генерация -> kruskal, усреднение по repeat прогонам.
struct Point {
    int n, m;
    double sortMs, dsuMs, totalMs;
    double normUs;   // микросекунд на (m * log2 m) - должна быть ~константой
};

static Point benchOne(int n, int m, unsigned seed, int repeat) {
    GenParams p;
    p.n = n; p.m = m; p.seed = seed;
    p.wMin = -1000; p.wMax = 1000;
    p.connected = true;

    // Генерацию не включаем в замер алгоритма (это подготовка данных).
    const Graph g = generate(p);

    double sSum = 0.0, dSum = 0.0, tSum = 0.0;
    for (int i = 0; i < repeat; ++i) {
        const MSTResult r = g.kruskal();
        sSum += r.sortTimeMs;
        dSum += r.dsuTimeMs;
        tSum += r.sortTimeMs + r.dsuTimeMs;
        if (i == 0) {
            CHECK(r.spansGraph);
            CHECK(static_cast<int>(r.treeEdges.size()) == n - 1);
        }
    }
    const double total = tSum / repeat;
    const double mlm = static_cast<double>(m) * std::log2(static_cast<double>(m));
    Point pt;
    pt.n = n; pt.m = m;
    pt.sortMs = sSum / repeat;
    pt.dsuMs = dSum / repeat;
    pt.totalMs = total;
    pt.normUs = (total / mlm) * 1000.0;   // ms -> us
    return pt;
}

static void sparseBenchmark() {
    std::cout << "== sparse benchmark: m = 5n, Release recommended ==\n";
    std::cout << std::fixed;
    std::cout << std::setw(8) << "n"
        << std::setw(10) << "m"
        << std::setw(12) << "sort_ms"
        << std::setw(12) << "dsu_ms"
        << std::setw(12) << "total_ms"
        << std::setw(16) << "us/(m lg m)" << "\n";

    std::vector<double> norms;
    const int sizes[] = { 2000, 5000, 10000, 20000, 40000, 80000 };
    for (int n : sizes) {
        const int m = 5 * n;
        const int repeat = (n <= 10000) ? 5 : 3;   // крупные - меньше повторов
        const Point pt = benchOne(n, m, 42, repeat);
        norms.push_back(pt.normUs);
        // Временные поля - 1 знак, нормировка - 4 знака (готовая таблица для записки).
        std::cout << std::setw(8) << pt.n
            << std::setw(10) << pt.m
            << std::setw(12) << std::setprecision(1) << pt.sortMs
            << std::setw(12) << std::setprecision(1) << pt.dsuMs
            << std::setw(12) << std::setprecision(1) << pt.totalMs
            << std::setw(16) << std::setprecision(4) << pt.normUs << "\n";
    }

    // Проверка "почти константы": max/min нормировки не более чем в 4 раза.
    double mn = norms.front(), mx = norms.front();
    for (double v : norms) { if (v < mn) mn = v; if (v > mx) mx = v; }
    std::cout << "\nnorm range: min=" << std::setprecision(4) << mn
        << " max=" << mx << " ratio=" << std::setprecision(2) << (mx / mn) << "\n";
    CHECK(mx / mn < 4.0);   // O(m log m): нормировка стабильна
    std::cout << "\n";
}

static void denseVsSparse() {
    std::cout << "== dense vs sparse at fixed n=2000 ==\n";
    const int n = 2000;
    const int mSparse = 5 * n;                 // 10000
    const int mDense = n * (n - 1) / 2;       // ~2e6 (полный граф)
    const Point ps = benchOne(n, mSparse, 42, 3);
    // Для плотного repeat=1 (тяжело).
    GenParams p; p.n = n; p.m = mDense; p.seed = 42; p.wMin = -1000; p.wMax = 1000;
    const Graph gd = generate(p);
    const MSTResult rd = gd.kruskal();
    const double td = rd.sortTimeMs + rd.dsuTimeMs;
    std::cout << std::fixed << std::setprecision(1);
    std::cout << "sparse m=" << mSparse << ": total=" << ps.totalMs << " ms\n";
    std::cout << "dense  m=" << mDense << ": total=" << td << " ms"
        << " (examined=" << rd.examined << ", early stop)\n";
    CHECK(rd.spansGraph);
    CHECK(static_cast<int>(rd.treeEdges.size()) == n - 1);
    std::cout << "\n";
}

static void timerSanity() {
    std::cout << "== timer sanity ==\n";
    const double ms = Timer::measure([] {
        volatile double s = 0;
        for (int i = 0; i < 1000000; ++i) s += i;
        });
    CHECK(ms > 0.0);
    const double avg = Timer::measureAvg([] {
        volatile double s = 0;
        for (int i = 0; i < 100000; ++i) s += i;
        }, 5);
    CHECK(avg > 0.0);
    std::cout << std::fixed << std::setprecision(5);
    std::cout << "single=" << ms << " ms, avg5=" << avg << " ms\n\n";
}

int main() {
    std::cout << "[stage6 v1]\n";
#ifdef NDEBUG
    std::cout << "build: RELEASE (numbers are representative)\n\n";
#else
    std::cout << "build: DEBUG (numbers inflated by checked iterators; "
        "rebuild Release for the report table)\n\n";
#endif
    try {
        timerSanity();
        sparseBenchmark();
        denseVsSparse();
    }
    catch (const std::exception& ex) {
        std::cout << "[EXCEPTION] " << ex.what() << "\n";
        return 2;
    }
    std::cout << "Checks: " << g_checks << ", failed: " << g_failed << "\n";
    if (g_failed == 0) std::cout << "ALL TESTS PASSED\n";
    return g_failed == 0 ? 0 : 1;
}