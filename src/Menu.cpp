#include "Menu.h"
#include "GraphIO.h"
#include "DSU.h"
#include "Timer.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace kruskal;

namespace {

    void printStepByStep(const Graph& g) {
        std::cout << "\n=== Kruskal's Algorithm Step-by-Step ===\n";
        const int n = g.vertexCount();
        if (n == 0) { std::cout << "Empty graph.\n\n"; return; }

        std::vector<Edge> es = g.edges();
        std::sort(es.begin(), es.end());

        std::cout << "Sorted edges:\n";
        for (const auto& e : es)
            std::cout << "  {" << e.u << "," << e.v << "} w=" << e.weight << "\n";

        DSU dsu(n);
        int step = 0;
        double total = 0.0;


        std::cout << "\nStep | Edge      | Weight   | Comp before | Action          | Comp after\n";
        std::cout << "-----|-----------|----------|-------------|-----------------|----------\n";

        for (const auto& e : es) {
            ++step;
            int compBefore = dsu.components();
            bool added = dsu.unite(e.u, e.v);
            int compAfter = dsu.components();

            std::ostringstream edgeStr;
            edgeStr << "{" << std::setw(2) << e.u << "," << std::setw(2) << e.v << "}";
            std::string edgeS = edgeStr.str();
            // Добиваем пробелами до 9 символов, если нужно
            while (edgeS.size() < 9) edgeS += ' ';

            std::cout << std::setw(4) << step
                << " | " << edgeS
                << " | " << std::setw(8) << std::fixed << std::setprecision(1) << e.weight
                << " | " << std::setw(11) << compBefore
                << " | ";
            if (added) {
                total += e.weight;
                std::cout << "ACCEPTED        | " << std::setw(8) << compAfter;
            }
            else {
                std::cout << "REJECTED (cycle)| " << std::setw(8) << compAfter;
            }
            std::cout << "\n";

            if (static_cast<int>(dsu.components()) == 1 && n > 0) break;
        }

        std::cout << "\nResult: W(T*) = " << std::fixed << std::setprecision(1) << total
            << ", components = " << dsu.components()
            << (dsu.components() == 1 ? " -> SPANNING TREE" : " -> FOREST")
            << "\n\n";
    }

    void runBatch(const std::string& dir) {
        std::cout << "\n=== Batch Test Run: " << dir << " ===\n";
        namespace fs = std::filesystem;
        std::error_code ec;

        std::vector<fs::directory_entry> files;
        for (const auto& entry : fs::directory_iterator(dir, ec)) {
            if (entry.path().extension() == ".txt") files.push_back(entry);
        }
        std::sort(files.begin(), files.end(), [](const auto& a, const auto& b) {
            return a.path().filename().string() < b.path().filename().string();
            });

        if (files.empty()) {
            std::cout << "No .txt files found in directory.\n\n";
            return;
        }

        std::cout << std::left << std::setw(30) << "File"
            << std::right << std::setw(6) << "n"
            << std::setw(6) << "m"
            << std::setw(12) << "W(MST)"
            << std::setw(6) << "comp"
            << std::setw(10) << "time_ms"
            << std::setw(6) << "OK" << "\n";
        std::cout << std::string(76, '-') << "\n";

        int passed = 0, failed = 0;
        for (const auto& f : files) {
            try {
                const Graph g = readFromFile(f.path().string());
                Timer t;
                const MSTResult r = g.kruskal();
                double ms = t.elapsedMs();
                bool ok = r.verify(g);
                if (ok) ++passed; else ++failed;

                std::cout << std::left << std::setw(30) << f.path().filename().string()
                    << std::right << std::setw(6) << g.vertexCount()
                    << std::setw(6) << g.edgeCount()
                    << std::setw(12) << std::fixed << std::setprecision(1) << r.totalWeight
                    << std::setw(6) << r.components
                    << std::setw(10) << std::setprecision(3) << ms
                    << std::setw(6) << (ok ? "PASS" : "FAIL") << "\n";
            }
            catch (const std::exception& ex) {
                ++failed;
                std::cout << std::left << std::setw(30) << f.path().filename().string()
                    << " ERROR: " << ex.what() << "\n";
            }
        }
        std::cout << "\nSummary: PASS=" << passed << " FAIL=" << failed << "\n\n";
    }

    void runBenchmark() {
        std::cout << "\n=== Benchmark: m = 5n (Release build) ===\n";
        std::cout << std::fixed << std::setprecision(1);
        std::cout << std::setw(8) << "n"
            << std::setw(10) << "m"
            << std::setw(12) << "sort_ms"
            << std::setw(12) << "dsu_ms"
            << std::setw(12) << "total_ms"
            << std::setw(16) << "us/(m*lg m)" << "\n";

        const int sizes[] = { 2000, 5000, 10000, 20000, 40000, 80000 };
        for (int n : sizes) {
            const int m = 5 * n;
            GenParams p; p.n = n; p.m = m; p.seed = 42;
            p.wMin = -1000; p.wMax = 1000; p.connected = true;
            const Graph g = generate(p);
            const MSTResult r = g.kruskal();
            double mlm = static_cast<double>(m) * std::log2(static_cast<double>(m));
            double norm = (r.sortTimeMs + r.dsuTimeMs) / mlm * 1000.0;

            std::cout << std::setw(8) << n
                << std::setw(10) << m
                << std::setw(12) << r.sortTimeMs
                << std::setw(12) << r.dsuTimeMs
                << std::setw(12) << (r.sortTimeMs + r.dsuTimeMs)
                << std::setw(16) << std::setprecision(4) << norm << "\n";
            std::cout << std::setprecision(1);
        }
        std::cout << "\n";
    }

    void runLimits() {
        std::cout << "\n=== Data Volume Limits Estimation ===\n";
        const double NORM_S = 6.5e-6;
        const size_t EDGE_BYTES = 16;

        std::cout << std::fixed << std::setprecision(1);
        std::cout << std::setw(12) << "Edges (m)"
            << std::setw(15) << "Time (s)"
            << std::setw(15) << "Memory (MB)"
            << std::setw(18) << "Screen output" << "\n";
        std::cout << std::string(60, '-') << "\n";

        for (long long m = 100000; m <= 100000000LL; m *= 5) {
            double mlm = static_cast<double>(m) * std::log2(static_cast<double>(m));
            double t = NORM_S * mlm;
            size_t mem = (EDGE_BYTES * static_cast<size_t>(m)) / (1024 * 1024);
            std::string screen = (m <= 10000) ? "Full" :
                (m <= 100000) ? "Partial" : "Summary only";
            std::cout << std::setw(12) << m
                << std::setw(15) << t
                << std::setw(15) << mem
                << std::setw(18) << screen << "\n";
        }

        std::cout << "\nConclusions:\n";
        std::cout << "- Memory: at 16 bytes/edge, hits GB range for m > 10^8.\n";
        std::cout << "- Time: reasonable (< 1 min) up to m ~ 10^6.\n";
        std::cout << "- Screen: full edge list feasible only for m < 10^4.\n\n";
    }

}

void kruskal::runInteractive() {
    Graph current;
    bool hasGraph = false;

    while (true) {
        std::cout << "+--------------------------------------------------+\n"
            << "|   MST -- KRUSKAL'S ALGORITHM                     |\n"
            << "+--------------------------------------------------+\n";
        if (hasGraph) {
            std::cout << "| Current graph: n=" << std::setw(5) << current.vertexCount()
                << " m=" << std::setw(5) << current.edgeCount() << "           |\n";
        }
        else {
            std::cout << "| Current graph: not loaded                        |\n";
        }
        std::cout << "+--------------------------------------------------+\n"
            << "|  1. Load graph from file                         |\n"
            << "|  2. Enter graph manually (n, m, edges)           |\n"
            << "|  3. Generate random graph                        |\n"
            << "|  4. Show current graph                           |\n"
            << "|  5. FIND MST (Kruskal)                           |\n"
            << "|  6. Show step-by-step protocol                   |\n"
            << "|  7. Verify result                                |\n"
            << "|  8. Save result to file                          |\n"
            << "|  9. Batch test run (tests/data/)                 |\n"
            << "| 10. Benchmark (time vs size)                     |\n"
            << "| 11. Data volume limits                           |\n"
            << "| 12. Visualisation                                |\n"
            << "|  0. Exit                                         |\n"
            << "+--------------------------------------------------+\n"
            << "Choice: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            continue;
        }
        std::cout << "\n";

        try {
            switch (choice) {
            case 0:
                std::cout << "Exiting.\n";
                return;

                        case 1: {
                std::cout << "File name (e.g., t04_classic_4v.txt) or full path: ";
                std::string filename;
                std::cin >> filename;
                
                std::string path = "tests/data/" + filename;
                bool loaded = false;
                
                try {
                    // Сначала ищем в папке tests/data/
                    current = readFromFile(path);
                    std::cout << "[INFO] Loaded from: " << path << "\n";
                    loaded = true;
                } catch (const std::exception&) {
                    // Если не нашли, пробуем путь точно так, как ввел пользователь
                    try {
                        current = readFromFile(filename);
                        std::cout << "[INFO] Loaded from: " << filename << "\n";
                        loaded = true;
                    } catch (const std::exception& ex2) {
                        std::cout << "[ERROR] Could not load file.\n";
                        std::cout << "Tried: '" << path << "' and '" << filename << "'\n";
                        std::cout << "Details: " << ex2.what() << "\n\n";
                    }
                }
                
                if (loaded) {
                    hasGraph = true;
                    std::cout << "Graph loaded: n=" << current.vertexCount()
                        << " m=" << current.edgeCount() << "\n\n";
                }
                break;
            }
            case 2: {
                int n, m;
                std::cout << "n (vertices): "; std::cin >> n;
                std::cout << "m (edges): ";   std::cin >> m;
                std::vector<Edge> edges;
                edges.reserve(m);
                std::cout << "Enter " << m << " edges (u v weight):\n";
                for (int i = 0; i < m; ++i) {
                    int u, v; double w;
                    std::cin >> u >> v >> w;
                    edges.emplace_back(u, v, w);
                }
                current = Graph(n, std::move(edges));
                hasGraph = true;
                std::cout << "Graph created: n=" << n << " m=" << m << "\n\n";
                break;
            }
            case 3: {
                GenParams p;
                std::cout << "n: "; std::cin >> p.n;
                std::cout << "m: "; std::cin >> p.m;
                std::cout << "wMin: "; std::cin >> p.wMin;
                std::cout << "wMax: "; std::cin >> p.wMax;
                std::cout << "seed: "; std::cin >> p.seed;
                p.connected = true;
                current = generate(p);
                hasGraph = true;
                std::cout << "Generated: n=" << p.n << " m=" << p.m << "\n\n";
                break;
            }
            case 4:
                if (!hasGraph) { std::cout << "No graph loaded.\n\n"; break; }
                std::cout << current << "\n";
                break;

            case 5: {
                if (!hasGraph) { std::cout << "No graph loaded.\n\n"; break; }
                Timer t;
                const MSTResult r = current.kruskal();
                double ms = t.elapsedMs();
                std::cout << r;
                std::cout << "Time: " << std::fixed << std::setprecision(3) << ms << " ms\n\n";
                break;
            }
            case 6:
                if (!hasGraph) { std::cout << "No graph loaded.\n\n"; break; }
                printStepByStep(current);
                break;

            case 7: {
                if (!hasGraph) { std::cout << "No graph loaded.\n\n"; break; }
                const MSTResult r = current.kruskal();
                bool ok = r.verify(current);
                std::cout << "Verification: " << (ok ? "PASSED" : "FAILED") << "\n\n";
                break;
            }
            case 8: {
                if (!hasGraph) { std::cout << "No graph loaded.\n\n"; break; }
                const MSTResult r = current.kruskal();
                std::cout << "Output filename: ";
                std::string path; std::cin >> path;
                std::ofstream out(path);
                out << r;
                std::cout << "Saved to " << path << "\n\n";
                break;
            }
            case 9: {
                namespace fs = std::filesystem;
                std::error_code ec;
                fs::path base = fs::current_path(ec);
                std::string dataDir;
                for (int up = 0; up < 8 && !ec; ++up) {
                    if (fs::exists(base / "tests" / "data", ec)) {
                        dataDir = (base / "tests" / "data").string() + "/";
                        break;
                    }
                    if (!base.has_parent_path() || base == base.parent_path()) break;
                    base = base.parent_path();
                }
                if (dataDir.empty()) dataDir = "tests/data/";
                runBatch(dataDir);
                break;
            }
            case 10:
                runBenchmark();
                break;
            case 11:
                runLimits();
                break;
            case 12: {  // Визуализация
                if (!hasGraph) { std::cout << "No graph loaded.\n\n"; break; }
                const MSTResult r = current.kruskal();

                // Исходный граф
                writeDot(current, "graph_before.dot");
                system("dot -Tpng -Gsize=50,50 -Gdpi=250 graph_before.dot -o graph_before.png");

                // После алгоритма (рёбра MST выделены красным)
                writeDot(current, "graph_after.dot", &r.treeEdges);
                system("dot -Tpng -Gsize=50,50 -Gdpi=250 graph_after.dot -o graph_after.png");
                
                std::cout << "Saved: graph_before.png, graph_after.png\n\n";
                break;
            }
            default:
                std::cout << "Invalid choice.\n\n";
            }
        }
        catch (const std::exception& ex) {
            std::cout << "[ERROR] " << ex.what() << "\n\n";
        }
    }
}

int kruskal::runCli(int argc, char** argv) {
    if (argc < 2) {
        runInteractive();
        return 0;
    }

    std::string cmd = argv[1];

    try {
        if (cmd == "--file" && argc >= 3) {
            const Graph g = readFromFile(argv[2]);
            const MSTResult r = g.kruskal();
            std::cout << r;
            return 0;
        }
        if (cmd == "--gen" && argc >= 4) {
            GenParams p;
            p.n = std::stoi(argv[2]);
            p.m = std::stoi(argv[3]);
            if (argc >= 5) p.seed = static_cast<unsigned>(std::stoul(argv[4]));
            p.connected = true;
            const Graph g = generate(p);
            const MSTResult r = g.kruskal();
            std::cout << r;
            return 0;
        }
        if (cmd == "--batch" && argc >= 3) {
            runBatch(argv[2]);
            return 0;
        }
        if (cmd == "--benchmark") {
            runBenchmark();
            return 0;
        }
        if (cmd == "--limits") {
            runLimits();
            return 0;
        }
    }
    catch (const std::exception& ex) {
        std::cerr << "[ERROR] " << ex.what() << "\n";
        return 1;
    }

    std::cerr << "Unknown command: " << cmd << "\n"
        << "Usage:\n"
        << "  main.exe                     interactive menu\n"
        << "  main.exe --file <path>       solve MST from file\n"
        << "  main.exe --gen n m [seed]    generate & solve\n"
        << "  main.exe --batch <dir>       batch test directory\n"
        << "  main.exe --benchmark         timing table\n"
        << "  main.exe --limits            data volume limits\n";
    return 1;
}