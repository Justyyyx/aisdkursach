#include "../graph.h"
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>
#include <sstream>
#include <string>

namespace {

struct IntLess {
    bool operator()(int a, int b) const { return a < b; }
};

struct TaggedItem {
    int key;
    int originalIndex;
};

struct TaggedKeyLess {
    bool operator()(const TaggedItem& a, const TaggedItem& b) const {
        return a.key < b.key;
    }
};

// Независимая реализация алгоритма Прима O(V^2) для перекрёстной проверки веса MST
int primTotalWeight(const Graph& g) {
    const int n = g.vertexCount();
    if (n <= 1) return 0;

    const int INF = std::numeric_limits<int>::max();
    DynamicArray<int> minEdge(static_cast<std::size_t>(n), INF);
    DynamicArray<bool> used(static_cast<std::size_t>(n), false);
    minEdge[0] = 0;

    int total = 0;
    for (int iter = 0; iter < n; ++iter) {
        int v = -1;
        for (int i = 0; i < n; ++i) {
            if (!used[static_cast<std::size_t>(i)] &&
                (v == -1 || minEdge[static_cast<std::size_t>(i)] < minEdge[static_cast<std::size_t>(v)])) {
                v = i;
            }
        }
        assert(v != -1 && minEdge[static_cast<std::size_t>(v)] != INF);
        used[static_cast<std::size_t>(v)] = true;
        total += minEdge[static_cast<std::size_t>(v)];

        for (int to = 0; to < n; ++to) {
            int w = g.edgeWeight(v, to);
            if (!used[static_cast<std::size_t>(to)] && w > 0 && w < minEdge[static_cast<std::size_t>(to)]) {
                minEdge[static_cast<std::size_t>(to)] = w;
            }
        }
    }
    return total;
}

void testContainers() {
    DynamicArray<int> arr;
    for (int i = 0; i < 200; ++i) arr.push_back(i * 3);
    assert(arr.size() == 200);
    assert(arr[0] == 0 && arr[199] == 597);

    DynamicArray<int> copyArr = arr;
    assert(copyArr.size() == 200 && copyArr[50] == 150);

    DoublyLinkedList<int> list;
    list.push_back(10);
    list.push_front(5);
    list.push_back(20);
    assert(list.size() == 3 && list.front() == 5 && list.back() == 20);
    list.pop_front();
    assert(list.front() == 10);
    list.pop_back();
    assert(list.back() == 10 && list.size() == 1);

    Stack<int> st;
    st.push(1); st.push(2); st.push(3);
    assert(st.top() == 3); st.pop();
    assert(st.top() == 2); st.pop();
    assert(st.top() == 1); st.pop();
    assert(st.empty());

    Queue<int> q;
    q.push(1); q.push(2); q.push(3);
    assert(q.front() == 1); q.pop();
    assert(q.front() == 2); q.pop();
    assert(q.front() == 3); q.pop();
    assert(q.empty());

    std::cout << "[PASS] Containers (DynamicArray, DoublyLinkedList, Stack, Queue)\n";
}

void testTimsort() {
    std::mt19937 rng(42);

    // 1. Случайный массив из 5000 элементов
    DynamicArray<int> randomArr;
    for (int i = 0; i < 5000; ++i) {
        randomArr.push_back(static_cast<int>(rng() % 2000) - 1000);
    }
    timsort(randomArr, IntLess());
    for (std::size_t i = 1; i < randomArr.size(); ++i) {
        assert(randomArr[i - 1] <= randomArr[i]);
    }

    // 2. Обратно отсортированный массив
    DynamicArray<int> revArr;
    for (int i = 2000; i >= 0; --i) revArr.push_back(i);
    timsort(revArr, IntLess());
    for (std::size_t i = 0; i < revArr.size(); ++i) {
        assert(revArr[i] == static_cast<int>(i));
    }

    // 3. Тест на устойчивость (одинаковые ключи обязаны сохранить исходный порядок)
    DynamicArray<TaggedItem> items;
    for (int i = 0; i < 3000; ++i) {
        TaggedItem it = {static_cast<int>(rng() % 25), i};
        items.push_back(it);
    }
    timsort(items, TaggedKeyLess());
    for (std::size_t i = 1; i < items.size(); ++i) {
        assert(items[i - 1].key <= items[i].key);
        if (items[i - 1].key == items[i].key) {
            assert(items[i - 1].originalIndex < items[i].originalIndex);
        }
    }

    // 4. Паттерн для активации режима галопа: два длинных блока с сильным перекосом
    DynamicArray<int> gallopArr;
    for (int i = 0; i < 500; ++i) gallopArr.push_back(i * 2);
    for (int i = 0; i < 500; ++i) gallopArr.push_back(i * 2 + 10000);
    for (int i = 0; i < 500; ++i) gallopArr.push_back(i * 2 + 1);
    timsort(gallopArr, IntLess());
    for (std::size_t i = 1; i < gallopArr.size(); ++i) {
        assert(gallopArr[i - 1] <= gallopArr[i]);
    }

    std::cout << "[PASS] Timsort (5000 random, reversed, stability, galloping)\n";
}

void testDSU() {
    DisjointSet dsu(6);
    assert(dsu.componentCount() == 6);
    assert(dsu.unite(0, 1));
    assert(dsu.unite(1, 2));
    assert(!dsu.unite(0, 2)); // цикл
    assert(dsu.connected(0, 2));
    assert(!dsu.connected(0, 3));
    assert(dsu.componentCount() == 4);

    assert(dsu.unite(3, 4));
    assert(dsu.unite(4, 5));
    assert(dsu.unite(2, 5));
    assert(dsu.componentCount() == 1);
    assert(dsu.connected(0, 5));

    std::cout << "[PASS] DisjointSet (path compression, union by rank, cycle check)\n";
}

void testGraphRepresentationsAndTraversals() {
    DynamicArray<std::string> names;
    const char* rawNames[] = {"A", "B", "C", "D", "E", "F", "G"};
    for (int i = 0; i < 7; ++i) names.push_back(rawNames[i]);

    const int rawMat[7][7] = {
        {0, 7, 0, 5, 0, 0, 0},
        {7, 0, 8, 9, 7, 0, 0},
        {0, 8, 0, 0, 5, 0, 0},
        {5, 9, 0, 0, 15, 6, 0},
        {0, 7, 5, 15, 0, 8, 9},
        {0, 0, 0, 6, 8, 0, 11},
        {0, 0, 0, 0, 9, 11, 0}
    };
    DynamicArray<int> flat;
    for (int i = 0; i < 7; ++i)
        for (int j = 0; j < 7; ++j)
            flat.push_back(rawMat[i][j]);

    Graph g(names, flat);
    assert(g.vertexCount() == 7);
    assert(g.edgeCount() == 11);
    assert(g.isConnected());

    // Проверка матрицы инцидентности: в каждом столбце ровно две единицы
    DynamicArray<int> inc = g.buildIncidenceMatrix();
    const std::size_t m = static_cast<std::size_t>(g.edgeCount());
    for (std::size_t e = 0; e < m; ++e) {
        int colSum = 0;
        for (std::size_t v = 0; v < 7; ++v) {
            colSum += inc[v * m + e];
        }
        assert(colSum == 2);
    }

    // Проверка BFS: A(0) -> B(1), D(3) -> C(2), E(4), F(5) -> G(6)
    DynamicArray<int> bfsOrder = g.bfs(0);
    assert(bfsOrder.size() == 7);
    assert(bfsOrder[0] == 0 && bfsOrder[1] == 1 && bfsOrder[2] == 3);

    // Проверка DFS
    DynamicArray<int> dfsOrder = g.dfs(0);
    assert(dfsOrder.size() == 7 && dfsOrder[0] == 0);

    // Проверка Краскала на классическом примере (вес должен быть 39)
    MSTResult mst = g.kruskalMST();
    assert(mst.isSpanningTree);
    assert(mst.edges.size() == 6);
    assert(mst.totalWeight == 39);
    assert(primTotalWeight(g) == 39);

    std::cout << "[PASS] Graph representations (adj matrix/list, incidence matrix), BFS, DFS, classic MST=39\n";
}

void testKruskalVsPrimRandom() {
    std::mt19937 rng(20261223);

    // 300 случайных связных графов от 2 до 35 вершин + полный граф на 50 вершинах
    for (int testIdx = 0; testIdx <= 300; ++testIdx) {
        const int n = (testIdx == 300) ? 50 : static_cast<int>(2 + rng() % 34);
        DynamicArray<std::string> names;
        for (int i = 0; i < n; ++i) {
            std::ostringstream oss;
            oss << "V" << i;
            names.push_back(oss.str());
        }

        DynamicArray<int> mat(static_cast<std::size_t>(n) * static_cast<std::size_t>(n), 0);
        // Гарантируем связность случайным остовным деревом
        for (int i = 1; i < n; ++i) {
            int p = static_cast<int>(rng() % static_cast<unsigned>(i));
            int w = static_cast<int>(1 + rng() % 1023);
            mat[static_cast<std::size_t>(i) * static_cast<std::size_t>(n) + static_cast<std::size_t>(p)] = w;
            mat[static_cast<std::size_t>(p) * static_cast<std::size_t>(n) + static_cast<std::size_t>(i)] = w;
        }
        // Добавляем дополнительные рёбра (для 50 вершин — полный граф K_50)
        for (int i = 0; i < n; ++i) {
            for (int j = i + 1; j < n; ++j) {
                std::size_t idx1 = static_cast<std::size_t>(i) * static_cast<std::size_t>(n) + static_cast<std::size_t>(j);
                std::size_t idx2 = static_cast<std::size_t>(j) * static_cast<std::size_t>(n) + static_cast<std::size_t>(i);
                if (mat[idx1] == 0 && (testIdx == 300 || (rng() % 100) < 35)) {
                    int w = static_cast<int>(1 + rng() % 1023);
                    mat[idx1] = w;
                    mat[idx2] = w;
                }
            }
        }

        Graph g(names, mat);
        assert(g.isConnected());
        MSTResult mst = g.kruskalMST();
        assert(mst.isSpanningTree);
        assert(static_cast<int>(mst.edges.size()) == n - 1);
        assert(mst.totalWeight == primTotalWeight(g));
    }

    std::cout << "[PASS] Kruskal vs Prim cross-check (300 random graphs + complete K_50 graph)\n";
}

} // namespace

int main() {
    testContainers();
    testTimsort();
    testDSU();
    testGraphRepresentationsAndTraversals();
    testKruskalVsPrimRandom();
    std::cout << "ALL UNIT TESTS PASSED!\n";
    return 0;
}
