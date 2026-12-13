// Graph.cpp - реализация класса Graph.
#include "Graph.h"
#include "DSU.h"
#include "Timer.h"

#include <algorithm>
#include <ostream>
#include <stdexcept>
#include <string>

namespace kruskal {

    // ---------- конструкторы ----------

    Graph::Graph() = default;

    Graph::Graph(int n) : n_(n) {
        if (n < 0) throw std::invalid_argument("Graph: negative vertex count");
    }

    Graph::Graph(int n, std::vector<Edge> edges) : n_(n), edges_(std::move(edges)) {
        if (n < 0) throw std::invalid_argument("Graph: negative vertex count");
        for (const auto& e : edges_) validateEdge(e.u, e.v);
        // кратные рёбра и петли с одинаковыми концами уже запрещены validateEdge;
        // дубликаты {u,v,w1}/{u,v,w2} разрешены (разные веса - разные рёбра в мультимножестве?
        // нет: по определению E - множество пар, кратных рёбер нет). Проверим уникальность пар:
        auto tmp = edges_;
        for (auto& e : tmp) { if (e.u > e.v) std::swap(e.u, e.v); }
        std::sort(tmp.begin(), tmp.end(), [](const Edge& a, const Edge& b) {
            return a.u != b.u ? a.u < b.u : a.v < b.v;
            });
        for (std::size_t i = 1; i < tmp.size(); ++i)
            if (tmp[i].u == tmp[i - 1].u && tmp[i].v == tmp[i - 1].v)
                throw std::invalid_argument(
                    "Graph: parallel edge {" + std::to_string(tmp[i].u) + "," +
                    std::to_string(tmp[i].v) + "}");
    }

    // Rule of Five: реализуем вручную для наглядности семантики.
    Graph::Graph(const Graph& other) : n_(other.n_), edges_(other.edges_) {}

    Graph::Graph(Graph&& other) noexcept
        : n_(other.n_), edges_(std::move(other.edges_)) {
        other.n_ = 0;   // moved-from состояние: валидный пустой граф
    }

    Graph& Graph::operator=(const Graph& other) {
        if (this != &other) {             // защита от самоприсваивания
            n_ = other.n_;
            edges_ = other.edges_;
        }
        return *this;
    }

    Graph& Graph::operator=(Graph&& other) noexcept {
        if (this != &other) {
            n_ = other.n_;
            edges_ = std::move(other.edges_);
            other.n_ = 0;
        }
        return *this;
    }

    Graph::~Graph() = default;

    // ---------- модификаторы ----------

    void Graph::validateEdge(int u, int v) const {
        if (u == v)
            throw std::invalid_argument(
                "Graph: loop not allowed (u == v == " + std::to_string(u) + ")");
        if (u < 0 || u >= n_ || v < 0 || v >= n_)
            throw std::out_of_range(
                "Graph: endpoint out of range [0," + std::to_string(n_) + ")");
    }

    void Graph::addEdge(int u, int v, double weight) {
        validateEdge(u, v);
        // проверка на кратное ребро (та же пара концов уже есть)
        const int lo = u < v ? u : v, hi = u < v ? v : u;
        for (const auto& e : edges_) {
            const int elo = e.u < e.v ? e.u : e.v, ehi = e.u < e.v ? e.v : e.u;
            if (elo == lo && ehi == hi)
                throw std::invalid_argument(
                    "Graph: parallel edge {" + std::to_string(lo) + "," +
                    std::to_string(hi) + "} already exists");
        }
        edges_.push_back(Edge(u, v, weight));
    }

    void Graph::setVertexCount(int n) {
        if (n < 0) throw std::invalid_argument("Graph: negative vertex count");
        if (!edges_.empty())
            throw std::logic_error("Graph: cannot change vertex count while edges exist");
        n_ = n;
    }

    void Graph::clear() { edges_.clear(); }

    // ---------- наблюдатели ----------

    int  Graph::vertexCount() const noexcept { return n_; }
    int  Graph::edgeCount()   const noexcept { return static_cast<int>(edges_.size()); }
    bool Graph::empty()       const noexcept { return edges_.empty(); }
    const std::vector<Edge>& Graph::edges() const noexcept { return edges_; }

    std::size_t Graph::memoryBytes() const noexcept {
        // сам объект + capacity вектора рёбер (реальное占用ное, не size)
        return sizeof(Graph) + edges_.capacity() * Edge::memoryBytes();
    }

    // ---------- вывод ----------

    std::ostream& operator<<(std::ostream& os, const Graph& g) {
        os << "Graph: n=" << g.vertexCount() << " m=" << g.edgeCount() << "\n";
        for (const auto& e : g.edges())
            os << "  {" << e.u << "," << e.v << "} w=" << e.weight << "\n";
        return os;
    }

    // ---------- АЛГОРИТМ КРАСКАЛА ----------
// Жадная стратегия: рёбра по возрастанию веса; ребро берётся,
// если соединяет РАЗНЫЕ компоненты (не создаёт цикл).
// Сложность: O(m log m) на сортировку + O(m * alpha(n)) на DSU-проход.
    MSTResult Graph::kruskal() const {
        MSTResult result;

        // Шаг 1. Копия + сортировка (замеряем отдельно).
        std::vector<Edge> es = edges_;
        result.sortTimeMs = Timer::measure([&] {
            std::sort(es.begin(), es.end());
            });

        // Шаг 2+3. DSU-проход (замеряем отдельно).
        result.dsuTimeMs = Timer::measure([&] {
            DSU dsu(n_);
            for (const auto& e : es) {
                ++result.examined;
                if (dsu.unite(e.u, e.v)) {
                    result.treeEdges.push_back(e);
                    result.totalWeight += e.weight;
                    if (static_cast<int>(result.treeEdges.size()) == n_ - 1) break;
                }
                else {
                    ++result.rejected;
                }
                result.components = dsu.components();
            }
            result.components = dsu.components();
            });

        result.spansGraph = (n_ > 0 && result.components == 1);
        return result;
    }

    bool Graph::isConnected() const {
        if (n_ == 0) return false;   // пустой граф связным не считаем
        DSU dsu(n_);
        for (const auto& e : edges_) dsu.unite(e.u, e.v);
        return dsu.components() == 1;
    }

} // namespace kruskal