// Graph.h - неориентированный взвешенный граф G = <V, E, w>.
// Представление: список рёбер (vector<Edge>) - оптимален для Краскала.
#ifndef KRUSKAL_GRAPH_H
#define KRUSKAL_GRAPH_H

#include "Edge.h"
#include "MSTResult.h"

#include <iosfwd>
#include <string>
#include <vector>

namespace kruskal {

    class Graph {
    public:
        // ---- Служебные функции-члены (требование задания: все объявлены явно) ----
        Graph();                                      // пустой граф, n=0
        explicit Graph(int n);                        // n вершин, без рёбер
        Graph(int n, std::vector<Edge> edges);        // из готового списка (с валидацией)

        Graph(const Graph& other);                    // копирующий конструктор
        Graph(Graph&& other) noexcept;                // перемещающий конструктор
        Graph& operator=(const Graph& other);         // копирующее присваивание
        Graph& operator=(Graph&& other) noexcept;     // перемещающее присваивание
        ~Graph();                                     // деструктор (неявного достаточно, но объявлен явно)

        // ---- Модификаторы ----
        void addEdge(int u, int v, double weight);    // с валидацией (петли/диапазон)
        void setVertexCount(int n);                   // изменить n (только если m==0)
        void clear();                                 // убрать все рёбра, оставить n

        // ---- Наблюдатели ----
        int  vertexCount() const noexcept;
        int  edgeCount()   const noexcept;
        bool empty()       const noexcept;            // m == 0
        const std::vector<Edge>& edges() const noexcept;

        // Главная функция-член: алгоритм Краскала.
        // Граф не изменяется (const): работаем с копией списка рёбер.
        MSTResult kruskal() const;

        // Проверка связности через DSU (пригодится в тестах и меню).
        bool isConnected() const;

        // ---- Оценка ресурсов (для этапа 8 --limits) ----
        std::size_t memoryBytes() const noexcept;     // оценка占用ной памяти объекта

        // ---- Диагностика ----
        static constexpr std::size_t edgeMemoryBytes() noexcept { return Edge::memoryBytes(); }

    private:
        void validateEdge(int u, int v) const;        // бросает при петле / выходе за [0,n)
        int n_ = 0;                                   // |V|
        std::vector<Edge> edges_;                     // E (с весами внутри Edge)
    };

    // Свободная функция вывода (не член, чтобы не тащить ostream в заголовок класса целиком)
    std::ostream& operator<<(std::ostream& os, const Graph& g);

} // namespace kruskal

#endif // KRUSKAL_GRAPH_H