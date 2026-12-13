// Generator.h - генерация тестовых графов с фиксированным seed.
#ifndef KRUSKAL_GENERATOR_H
#define KRUSKAL_GENERATOR_H

#include "Graph.h"

#include <vector>

namespace kruskal {

    struct GenParams {
        int n = 10;               // число вершин
        int m = 20;               // число рёбер
        double wMin = 1.0;        // диапазон весов
        double wMax = 100.0;
        bool connected = true;    // гарантировать связность (остов по построению)
        bool integerWeights = true;
        unsigned seed = 42;       // воспроизводимость на любой платформе
    };

    // Случайный граф по параметрам. Бросает invalid_argument при невозможных n, m.
    Graph generate(const GenParams& p);

    // Специальные формы (для целевых тестов):
    Graph genComplete(int n, unsigned seed, double wMin = 1.0, double wMax = 100.0);
    Graph genStar(int n, unsigned seed, double wMin = 1.0, double wMax = 100.0);
    Graph genPath(int n, unsigned seed, double wMin = 1.0, double wMax = 100.0);
    Graph genEqualWeights(int n, double weight = 7.0);   // полный граф, все веса равны
    Graph genDisconnected(const std::vector<int>& partSizes, unsigned seed);

} // namespace kruskal

#endif // KRUSKAL_GENERATOR_H