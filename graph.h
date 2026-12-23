#ifndef GRAPH_H
#define GRAPH_H

#include "containers.h"
#include "dsu.h"
#include "timsort.h"
#include <string>

struct Edge {
    int u;
    int v;
    int weight;
};

struct AdjNode {
    int to;
    int weight;
};

struct KruskalStep {
    Edge edge;
    bool accepted;
    int componentsAfter;
};

struct MSTResult {
    DynamicArray<Edge> edges;
    DynamicArray<KruskalStep> trace;
    int totalWeight;
    int componentCount;
    bool isSpanningTree;

    MSTResult() : totalWeight(0), componentCount(0), isSpanningTree(false) {}
};

// ============================================================================
// Неориентированный взвешенный граф с поддержкой трёх представлений:
//   - матрица смежности (плоский массив N x N);
//   - списки смежности (для обходов BFS и DFS);
//   - матрица инцидентности (N x M, строится по списку рёбер);
//   - список рёбер (вход для алгоритма Краскала).
// ============================================================================
class Graph {
public:
    Graph(const DynamicArray<std::string>& vertexNames,
          const DynamicArray<int>& flatAdjMatrix);

    int vertexCount() const noexcept { return n_; }
    int edgeCount() const noexcept { return static_cast<int>(edges_.size()); }

    const DynamicArray<std::string>& vertexNames() const noexcept { return names_; }
    const std::string& vertexName(int v) const { return names_[static_cast<std::size_t>(v)]; }

    // 1. Матрица смежности
    int edgeWeight(int u, int v) const;
    const DynamicArray<int>& adjacencyMatrix() const noexcept { return adjMatrix_; }

    // 2. Списки смежности
    const DynamicArray<AdjNode>& neighbors(int v) const {
        return adjList_[static_cast<std::size_t>(v)];
    }

    // 3. Список рёбер и матрица инцидентности (N x M, хранится построчно)
    const DynamicArray<Edge>& edges() const noexcept { return edges_; }
    DynamicArray<int> buildIncidenceMatrix() const;

    // Обходы графа (BFS — на очереди, DFS — итеративно на стеке)
    DynamicArray<int> bfs(int start) const;
    DynamicArray<int> dfs(int start) const;
    DynamicArray<int> connectedComponents() const;
    bool isConnected() const;

    // Построение минимального остовного дерева алгоритмом Краскала
    MSTResult kruskalMST() const;

    // Построение подграфа (например, самого остовного дерева) для обхода
    Graph subgraphFromEdges(const DynamicArray<Edge>& selectedEdges) const;

private:
    int n_;
    DynamicArray<std::string> names_;
    DynamicArray<int> adjMatrix_;
    DynamicArray<DynamicArray<AdjNode> > adjList_;
    DynamicArray<Edge> edges_;
};

#endif // GRAPH_H
