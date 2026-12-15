// MSTResult.cpp - вывод и верификация результата
#include "MSTResult.h"
#include "Graph.h"
#include "DSU.h"

#include <algorithm>
#include <ostream>

namespace kruskal {

    bool MSTResult::verify(const Graph& g) const {
        const int n = g.vertexCount();

        // Каждое ребро результата должно принадлежать исходному графу
        for (const auto& t : treeEdges) {
            bool found = false;
            for (const auto& e : g.edges())
                if (e == t) { found = true; break; }
            if (!found) return false;
        }

        // Ацикличность + подсчёт компонент через новый DSU
        // (независимо от того DSU, что работал внутри kruskal)
        DSU d(n);
        for (const auto& t : treeEdges)
            if (!d.unite(t.u, t.v)) return false;   // цикл в "дереве"!

        // Число рёбер леса = n - components.
        if (static_cast<int>(treeEdges.size()) != n - d.components()) return false;

        // Согласованность полей результата.
        if (components != d.components()) return false;
        if (spansGraph != (d.components() == 1 && n > 0)) return false;

        // Если заявлено дерево: ровно n-1 ребро.
        if (spansGraph && static_cast<int>(treeEdges.size()) != n - 1) return false;

        // Пересчёт суммы весов.
        double sum = 0.0;
        for (const auto& t : treeEdges) sum += t.weight;
        if (sum != totalWeight) return false;

        return true;
    }

    void MSTResult::print(std::ostream& os) const {
        os << (spansGraph ? "MST (spanning tree)" : "Spanning FOREST (graph is disconnected)")
            << "\n";
        os << "edges = " << treeEdges.size()
            << ", components = " << components
            << ", total weight = " << totalWeight << "\n";
        for (const auto& e : treeEdges)
            os << "  {" << e.u << "," << e.v << "} w=" << e.weight << "\n";
        os << "examined = " << examined << ", rejected = " << rejected << "\n";
    }

    std::ostream& operator<<(std::ostream& os, const MSTResult& r) {
        r.print(os);
        return os;
    }

} // namespace kruskal