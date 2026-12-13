// stage4_test.cpp - GraphIO tests (stage 4), final.
// Embedded data + on-disk tests/data located by walking up from the exe path.
// Working directory does NOT matter (VS CMake may set it to out/build/...).
#include "GraphIO.h"
#include "Graph.h"
#include "MSTResult.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <system_error>

using namespace kruskal;

static int g_checks = 0, g_failed = 0;
#define CHECK(cond) do { ++g_checks; if (!(cond)) { ++g_failed; \
    std::cout << "[FAIL] " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; } } while(false)

// ---------- встроенные тестовые данные ----------
struct Case {
    const char* name;
    const char* text;
    double weight;
    bool tree;
    int comp;
};

static const Case kGood[] = {
    { "t01_single_vertex",    "1 0\n", 0.0, true, 1 },
    { "t02_two_vertices",     "2 1\n0 1 4\n", 4.0, true, 1 },
    { "t03_triangle_equal",   "3 3\n0 1 7\n1 2 7\n0 2 7\n", 14.0, true, 1 },
    { "t04_classic_4v",       "4 5\n0 1 5\n0 2 3\n1 2 2\n1 3 6\n2 3 4\n", 9.0, true, 1 },
    { "t05_negative_weights", "4 5\n0 1 -5\n1 2 -2\n2 3 0\n0 3 4\n0 2 -1\n", -7.0, true, 1 },
    { "t06_disconnected",     "5 3\n0 1 1\n1 2 2\n3 4 3\n", 6.0, false, 2 },
    { "t07_complete_K6",
     "6 15\n0 1 1\n0 2 2\n0 3 3\n0 4 4\n0 5 5\n1 2 6\n1 3 7\n1 4 8\n"
     "1 5 9\n2 3 10\n2 4 11\n2 5 12\n3 4 13\n3 5 14\n4 5 15\n", 15.0, true, 1 },
    { "t08_tree_input",       "4 3\n0 1 10\n1 2 20\n2 3 30\n", 60.0, true, 1 },
    { "t09_star",             "5 4\n0 1 3\n0 2 1\n0 3 4\n0 4 2\n", 10.0, true, 1 },
};

// ---------- тесты ----------
static void testEmbedded() {
    std::cout << "== embedded cases: parse -> kruskal -> verify ==\n";
    for (const auto& c : kGood) {
        std::istringstream in(c.text);
        const Graph g = readFromStream(in);
        const MSTResult r = g.kruskal();
        std::cout << c.name << ": W=" << r.totalWeight
            << (r.spansGraph ? " TREE" : " FOREST")
            << " comp=" << r.components << "\n";
        CHECK(r.totalWeight == c.weight);
        CHECK(r.spansGraph == c.tree);
        CHECK(r.components == c.comp);
        CHECK(r.verify(g));
    }
    std::cout << "\n";
}

static void testStreams() {
    std::cout << "== stream parsing / round-trip via stringstream ==\n";

    std::istringstream in(
        "# comment\n\n3 3   # n m\n0 1 -2.5\n\n1 2 0\n0 2 -1e2  # sci\n");
    const Graph g = readFromStream(in);
    CHECK(g.vertexCount() == 3 && g.edgeCount() == 3);
    CHECK(g.edges()[2].weight == -100.0);

    std::ostringstream out;
    writeToStream(g, out);
    std::istringstream back(out.str());
    const Graph restored = readFromStream(back);
    CHECK(restored.edges() == g.edges());

    struct BadCase { const char* text; const char* fragment; };
    const BadCase bads[] = {
        { "# nothing\n",         "unexpected end" },
        { "3 1\n0 1 abc\n",      "bad weight" },
        { "3 2\n0 1 5\n",        "unexpected end" },
        { "-1 0\n",              "negative" },
        { "2 1\n0 1 5\n1 0 3\n", "extra data" },
        { "x 1\n",               "bad integer" },
        { "3 1\n0 1 5junk\n",    "bad weight" },
        { "3 1\n0 0 5\n",        "loop" },
        { "3 1\n0 3 5\n",        "out of range" },
        { "3 2\n0 1 5\n1 0 7\n", "parallel" },
    };
    for (const auto& b : bads) {
        std::istringstream bin(b.text);
        bool ok = false;
        try { const Graph bad = readFromStream(bin); }
        catch (const std::exception& ex) {
            ok = std::string(ex.what()).find(b.fragment) != std::string::npos;
            if (!ok) std::cout << "  msg was: " << ex.what() << "\n";
        }
        CHECK(ok);
    }
    std::cout << "ok\n\n";
}

// Поиск папки tests/data: идём вверх от каталога самого exe,
// ищем корень проекта по маркеру (CMakeLists.txt + tests/data).
// Не зависит от рабочего каталога и настроек IDE.
static std::string dataDir(const char* argv0) {
    namespace fs = std::filesystem;
    std::error_code ec;

    auto isProjectRoot = [&](const fs::path& d) {
        return fs::exists(d / "CMakeLists.txt", ec) &&
            fs::is_directory(d / "tests" / "data", ec);
        };

    // 1. От каталога exe вверх.
    if (argv0) {
        fs::path d = fs::absolute(fs::path(argv0), ec).parent_path();
        for (int i = 0; i < 8 && !ec; ++i) {
            if (isProjectRoot(d)) return (d / "tests" / "data").string() + "/";
            if (!d.has_parent_path() || d == d.parent_path()) break;
            d = d.parent_path();
        }
    }

    // 2. Запасной: от рабочего каталога вверх.
    fs::path b = fs::current_path(ec);
    for (int i = 0; i < 8 && !ec; ++i) {
        if (fs::exists(b / "tests" / "data" / "t04_classic_4v.txt", ec))
            return (b / "tests" / "data").string() + "/";
        if (!b.has_parent_path() || b == b.parent_path()) break;
        b = b.parent_path();
    }
    return "tests/data/";
}

static void testFiles(const std::string& dir) {
    std::cout << "== file-based tests, dir: " << dir << " ==\n";

    for (const auto& c : kGood) {
        const Graph g = readFromFile(dir + c.name + ".txt");
        const MSTResult r = g.kruskal();
        CHECK(r.totalWeight == c.weight);
        CHECK(r.spansGraph == c.tree);
        CHECK(r.components == c.comp);
        CHECK(r.verify(g));
    }
    std::cout << "9 good files loaded and solved\n";

    const char* bad[] = { "bad_loop.txt", "bad_parallel.txt", "bad_range.txt" };
    for (const char* name : bad) {
        bool threw = false;
        try { const Graph g = readFromFile(dir + name); }
        catch (const std::exception& ex) {
            threw = true;
            std::cout << name << " -> rejected: " << ex.what() << "\n";
        }
        CHECK(threw);
    }
    bool threw = false;
    try { const Graph g = readFromFile(dir + "no_such_file.txt"); }
    catch (const GraphFormatError&) { threw = true; }
    CHECK(threw);

    const Graph original = readFromFile(dir + "t04_classic_4v.txt");
    const std::string tmp = "roundtrip_tmp.txt";
    writeToFile(original, tmp);
    const Graph back = readFromFile(tmp);
    CHECK(back.edges() == original.edges());
    std::remove(tmp.c_str());
    std::cout << "ok\n\n";
}

int main(int argc, char** argv) {
    std::cout << "[stage4 final]\n";
    std::cout << "exe: " << (argc > 0 ? argv[0] : "?") << "\n\n";

    try {
        testEmbedded();
        testStreams();
        testFiles(dataDir(argc > 0 ? argv[0] : nullptr));
    }
    catch (const std::exception& ex) {
        std::cout << "[EXCEPTION] " << ex.what() << "\n";
        return 2;
    }

    std::cout << "Checks: " << g_checks << ", failed: " << g_failed << "\n";
    if (g_failed == 0) std::cout << "ALL TESTS PASSED\n";
    return g_failed == 0 ? 0 : 1;
}