#ifndef DSU_H
#define DSU_H

#include "containers.h"
#include <cstddef>

// ============================================================================
// Система непересекающихся множеств (СНМ / Disjoint Set Union)
// Эвристики: сжатие путей (path compression) + объединение по рангу (union by rank)
// Амортизированная сложность операций: O(alpha(N))
// ============================================================================
class DisjointSet {
public:
    explicit DisjointSet(int count);

    int find(int element);
    bool unite(int a, int b);
    bool connected(int a, int b);

    int componentCount() const noexcept { return components_; }
    int size() const noexcept { return static_cast<int>(parent_.size()); }

private:
    DynamicArray<int> parent_;
    DynamicArray<int> rank_;
    int components_;
};

#endif // DSU_H
