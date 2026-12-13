// DSU.cpp - реализация системы непересекающихся множеств.
#include "DSU.h"

#include <algorithm>    // std::fill
#include <numeric>      // std::iota
#include <stdexcept>
#include <string>

namespace kruskal {

    namespace {
        // Проверка ДО выделения памяти: вызывается в списке инициализации конструктора.
        // Если бросить исключение здесь, векторы ещё не созданы -> корректный invalid_argument.
        std::size_t checkedSize(int n) {
            if (n < 0) throw std::invalid_argument("DSU: negative size");
            return static_cast<std::size_t>(n);
        }
    } // анонимный namespace

    DSU::DSU(int n) : parent_(checkedSize(n)),
        rank_(static_cast<std::size_t>(n), 0),
        components_(n) {
        std::iota(parent_.begin(), parent_.end(), 0);
    }

    void DSU::checkIndex(int x) const {
        if (x < 0 || x >= static_cast<int>(parent_.size()))
            throw std::out_of_range("DSU: index " + std::to_string(x) + " out of range");
    }

    int DSU::find(int x) {
        checkIndex(x);
        // Итеративное сжатие путей: без рекурсии -> нет риска переполнения стека.
        int root = x;
        while (parent_[root] != root) root = parent_[root];
        while (parent_[x] != root) {
            const int next = parent_[x];
            parent_[x] = root;
            x = next;
        }
        return root;
    }

    bool DSU::unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return false;          // уже связаны -> ребро замкнуло бы цикл
        if (rank_[a] < rank_[b]) { int t = a; a = b; b = t; }
        parent_[b] = a;
        if (rank_[a] == rank_[b]) ++rank_[a];
        --components_;
        return true;
    }

    bool DSU::connected(int a, int b) {
        return find(a) == find(b);
    }

    int DSU::components() const noexcept { return components_; }
    int DSU::size() const noexcept { return static_cast<int>(parent_.size()); }

    void DSU::reset() {
        std::iota(parent_.begin(), parent_.end(), 0);
        std::fill(rank_.begin(), rank_.end(), 0);
        components_ = static_cast<int>(parent_.size());
    }

} // namespace kruskal