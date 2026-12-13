// DSU.h - система непересекающихся множеств (Disjoint Set Union).
// Эвристики: объединение по рангу + сжатие путей.
// Амортизированная сложность find/unite: O(alpha(n)) ~ O(1).
#ifndef KRUSKAL_DSU_H
#define KRUSKAL_DSU_H

#include <vector>

namespace kruskal {

    class DSU {
    public:
        explicit DSU(int n);              // n singleton-множеств {0},{1},...,{n-1}

        DSU(const DSU&) = delete;             // копирование запрещено на уровне компиляции
        DSU& operator=(const DSU&) = delete;  // (требование задания о блокировке ненужных функций)
        DSU(DSU&&) noexcept = default;        // перемещение разрешено (дёшево, vector)
        DSU& operator=(DSU&&) noexcept = default;
        ~DSU() = default;                     // неявный деструктор достаточен: vector сам всё освободит

        int  find(int x);                 // представитель множества; сжатие путей
        bool unite(int a, int b);         // false, если a и b уже в одном множестве (цикл!)
        bool connected(int a, int b);     // find(a)==find(b)
        int  components() const noexcept; // текущее число компонент
        int  size() const noexcept;       // число элементов n
        void reset();                     // вернуть все элементы в singleton-состояние

    private:
        void checkIndex(int x) const;     // бросает std::out_of_range при выходе за диапазон
        std::vector<int> parent_;
        std::vector<int> rank_;
        int components_ = 0;
    };

} // namespace kruskal

#endif // KRUSKAL_DSU_H