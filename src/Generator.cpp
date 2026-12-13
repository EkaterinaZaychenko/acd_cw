// Generator.cpp - реализация генератора тестовых графов.
#include "Generator.h"

#include <algorithm>
#include <random>
#include <set>
#include <stdexcept>
#include <utility>

namespace kruskal {

    namespace {

        double drawWeight(std::mt19937& rng, const GenParams& p) {
            if (p.integerWeights) {
                std::uniform_int_distribution<int> d(static_cast<int>(p.wMin),
                    static_cast<int>(p.wMax));
                return static_cast<double>(d(rng));
            }
            std::uniform_real_distribution<double> d(p.wMin, p.wMax);
            return d(rng);
        }

        void validateParams(int n, int m) {
            if (n < 1)
                throw std::invalid_argument("Generator: n must be >= 1");
            const long long maxM = 1LL * n * (n - 1) / 2;
            if (m < 0 || m > maxM)
                throw std::invalid_argument("Generator: m out of range [0, n*(n-1)/2]");
        }

    } // анонимный namespace

    Graph generate(const GenParams& p) {
        validateParams(p.n, p.m);
        if (p.connected && p.m < p.n - 1)
            throw std::invalid_argument("Generator: connected graph needs m >= n-1");
        if (p.wMin > p.wMax)
            throw std::invalid_argument("Generator: wMin > wMax");

        std::mt19937 rng(p.seed);
        std::vector<Edge> edges;
        edges.reserve(static_cast<std::size_t>(p.m));

        std::set<std::pair<int, int>> used;   // нормализованные пары -> запрет кратных рёбер
        auto addEdge = [&](int u, int v) {
            const int lo = u < v ? u : v, hi = u < v ? v : u;
            used.insert({ lo, hi });
            edges.push_back(Edge(u, v, drawWeight(rng, p)));
            };

        int have = 0;

        // Шаг 1. Связность по построению: случайное остовное дерево.
        // Вершина i цепляется к случайной уже добавленной j < i.
        if (p.connected) {
            for (int i = 1; i < p.n; ++i) {
                std::uniform_int_distribution<int> d(0, i - 1);
                addEdge(d(rng), i);
                ++have;
            }
        }

        // Шаг 2. Добор оставшихся рёбер.
        const long long maxM = 1LL * p.n * (p.n - 1) / 2;
        if (p.m > maxM * 3 / 5) {
            // Плотный граф: список всех свободных пар + перемешивание
            // (иначе ожидание уникальной пары растёт как у собирателя купонов).
            std::vector<std::pair<int, int>> free;
            for (int u = 0; u < p.n; ++u)
                for (int v = u + 1; v < p.n; ++v)
                    if (!used.count({ u, v })) free.push_back({ u, v });
            std::shuffle(free.begin(), free.end(), rng);
            for (const auto& uv : free) {
                if (have >= p.m) break;
                addEdge(uv.first, uv.second);
                ++have;
            }
        }
        else {
            // Разреженный граф: случайные пары, пропускаем занятые.
            std::uniform_int_distribution<int> d(0, p.n - 1);
            while (have < p.m) {
                const int u = d(rng), v = d(rng);
                if (u == v) continue;
                const int lo = u < v ? u : v, hi = u < v ? v : u;
                if (used.count({ lo, hi })) continue;
                addEdge(u, v);
                ++have;
            }
        }

        return Graph(p.n, std::move(edges));
    }

    // ---------- специальные формы ----------

    Graph genComplete(int n, unsigned seed, double wMin, double wMax) {
        GenParams p;
        p.n = n;
        p.m = n * (n - 1) / 2;
        p.wMin = wMin; p.wMax = wMax;
        p.connected = true;
        p.seed = seed;
        return generate(p);
    }

    Graph genStar(int n, unsigned seed, double wMin, double wMax) {
        if (n < 1) throw std::invalid_argument("genStar: n must be >= 1");
        std::mt19937 rng(seed);
        GenParams tmp; tmp.wMin = wMin; tmp.wMax = wMax; tmp.seed = seed;
        std::vector<Edge> es;
        for (int i = 1; i < n; ++i)
            es.push_back(Edge(0, i, drawWeight(rng, tmp)));
        return Graph(n, std::move(es));
    }

    Graph genPath(int n, unsigned seed, double wMin, double wMax) {
        if (n < 1) throw std::invalid_argument("genPath: n must be >= 1");
        std::mt19937 rng(seed);
        GenParams tmp; tmp.wMin = wMin; tmp.wMax = wMax; tmp.seed = seed;
        std::vector<Edge> es;
        for (int i = 0; i + 1 < n; ++i)
            es.push_back(Edge(i, i + 1, drawWeight(rng, tmp)));
        return Graph(n, std::move(es));
    }

    Graph genEqualWeights(int n, double weight) {
        if (n < 1) throw std::invalid_argument("genEqualWeights: n must be >= 1");
        std::vector<Edge> es;
        for (int u = 0; u < n; ++u)
            for (int v = u + 1; v < n; ++v)
                es.push_back(Edge(u, v, weight));
        return Graph(n, std::move(es));
    }

    Graph genDisconnected(const std::vector<int>& partSizes, unsigned seed) {
        if (partSizes.size() < 2)
            throw std::invalid_argument("genDisconnected: need at least 2 parts");
        std::mt19937 rng(seed);
        GenParams tmp; tmp.seed = seed;
        std::vector<Edge> es;
        int offset = 0;
        for (int size : partSizes) {
            if (size < 1) throw std::invalid_argument("genDisconnected: part size >= 1");
            for (int i = 1; i < size; ++i) {
                std::uniform_int_distribution<int> d(0, i - 1);
                es.push_back(Edge(offset + d(rng), offset + i, drawWeight(rng, tmp)));
            }
            offset += size;
        }
        return Graph(offset, std::move(es));
    }

} // namespace kruskal