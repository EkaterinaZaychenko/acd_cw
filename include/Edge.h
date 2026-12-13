// Edge.h - ребро неориентированного взвешенного графа.
// Ребро {u,v} == {v,u}: порядок концов не важен.
#ifndef KRUSKAL_EDGE_H
#define KRUSKAL_EDGE_H

#include <cstddef>
#include <functional>

namespace kruskal {

    struct Edge {
        int u = 0;          // конец 1, 0 <= u < n
        int v = 0;          // конец 2, 0 <= v < n
        double weight = 0.0;

        constexpr Edge() noexcept = default;
        constexpr Edge(int a, int b, double w) noexcept : u(a), v(b), weight(w) {}

        // Оценка памяти одного ребра (для этапа 8 --limits)
        static constexpr std::size_t memoryBytes() noexcept { return sizeof(Edge); }
    };

    // Равенство рёбер КАК МНОЖЕСТВ: {u,v} == {v,u}, вес обязан совпадать.
    inline bool operator==(const Edge& a, const Edge& b) noexcept {
        return a.weight == b.weight &&
            ((a.u == b.u && a.v == b.v) || (a.u == b.v && a.v == b.u));
    }

    inline bool operator!=(const Edge& a, const Edge& b) noexcept { return !(a == b); }

    // Порядок для std::sort: вес -> меньший конец -> больший конец.
    // Лексикографика даёт ДЕТЕРМИНИРОВАННОСТЬ при равных весах:
    // результат воспроизводим между запусками и платформами.
    // ВНИМАНИЕ: это НЕ оператор "меньше" в математическом смысле для ==,
    // т.к. равенство выше игнорирует порядок концов, а сравнение нормализует их.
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

// Хеш для возможного использования в unordered_set (понадобится в Generator).
namespace std {
    template <>
    struct hash<kruskal::Edge> {
        std::size_t operator()(const kruskal::Edge& e) const noexcept {
            const int lo = e.u < e.v ? e.u : e.v;
            const int hi = e.u < e.v ? e.v : e.u;
            std::size_t h = std::hash<int>{}(lo);
            h ^= std::hash<int>{}(hi)+0x9e3779b9u + (h << 6) + (h >> 2);
            // вес сознательно не хешируем: допустимы -0.0/+0.0 и т.п.
            return h;
        }
    };
} // namespace std

#endif // KRUSKAL_EDGE_H