// Edge.h - ребро неориентированного взвешенного графа.
// Ребро {u,v} == {v,u}:
#ifndef KRUSKAL_EDGE_H
#define KRUSKAL_EDGE_H

#include <cstddef>
#include <functional>

namespace kruskal {

    struct Edge {
        int u = 0;
        int v = 0;
        double weight = 0.0;

        constexpr Edge() noexcept = default;
        constexpr Edge(int a, int b, double w) noexcept : u(a), v(b), weight(w) {}

        static constexpr std::size_t memoryBytes() noexcept { return sizeof(Edge); }
    };

    inline bool operator==(const Edge& a, const Edge& b) noexcept {
        return a.weight == b.weight &&
            ((a.u == b.u && a.v == b.v) || (a.u == b.v && a.v == b.u));
    }

    inline bool operator!=(const Edge& a, const Edge& b) noexcept { return !(a == b); }

    inline bool operator<(const Edge& a, const Edge& b) noexcept {
        if (a.weight != b.weight) return a.weight < b.weight;
        const int aLo = a.u < a.v ? a.u : a.v;
        const int aHi = a.u < a.v ? a.v : a.u;
        const int bLo = b.u < b.v ? b.u : b.v;
        const int bHi = b.u < b.v ? b.v : b.u;
        if (aLo != bLo) return aLo < bLo;
        return aHi < bHi;
    }

} // namespace kruskal

namespace std {
    template <>
    struct hash<kruskal::Edge> {
        std::size_t operator()(const kruskal::Edge& e) const noexcept {
            const int lo = e.u < e.v ? e.u : e.v;
            const int hi = e.u < e.v ? e.v : e.u;
            std::size_t h = std::hash<int>{}(lo);
            h ^= std::hash<int>{}(hi)+0x9e3779b9u + (h << 6) + (h >> 2);
            return h;
        }
    };
} // namespace std

#endif