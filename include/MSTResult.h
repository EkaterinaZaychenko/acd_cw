// MSTResult.h - результат работы алгоритма Краскала.
// Отдельная структура: результат НЕ является частью объекта Graph.
#ifndef KRUSKAL_MSTRESULT_H
#define KRUSKAL_MSTRESULT_H

#include "Edge.h"

#include <iosfwd>
#include <vector>

namespace kruskal {

    class Graph;   // предварительное объявление: избегаем циклических include

    struct MSTResult {
        std::vector<Edge> treeEdges;   // рёбра MST (или стягивающего леса)
        double totalWeight = 0.0;      // W(T*)
        bool   spansGraph = false;    // true = дерево (граф связен), false = лес
        int    components = 0;        // число компонент связности после прохода
        long long rejected = 0;        // сколько рёбер отклонено (замыкали цикл)
        long long examined = 0;        // сколько рёбер просмотрено до остановки
        double sortTimeMs = 0.0;      // время сортировки рёбер
        double dsuTimeMs = 0.0;      // время DSU-прохода

        // Независимая проверка результата (НЕ повторение алгоритма):
        // рёбра принадлежат графу, циклов нет, все вершины покрыты,
        // при spansGraph: ровно n-1 ребро и связность.
        bool verify(const Graph& g) const;

        void print(std::ostream& os) const;
    };

    std::ostream& operator<<(std::ostream& os, const MSTResult& r);

} // namespace kruskal

#endif // KRUSKAL_MSTRESULT_H