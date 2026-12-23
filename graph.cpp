#include "graph.h"
#include <stdexcept>
#include <utility>

namespace {

struct EdgeOrder {
    bool operator()(const Edge& a, const Edge& b) const {
        if (a.weight != b.weight) {
            return a.weight < b.weight;
        }
        if (a.u != b.u) {
            return a.u < b.u;
        }
        return a.v < b.v;
    }
};

} // namespace

// ============================================================================
// Реализация DisjointSet (СНМ)
// ============================================================================
DisjointSet::DisjointSet(int count)
    : parent_(static_cast<std::size_t>(count > 0 ? count : 0), 0),
      rank_(static_cast<std::size_t>(count > 0 ? count : 0), 0),
      components_(count > 0 ? count : 0) {
    if (count < 0) {
        throw std::invalid_argument("DisjointSet: negative size");
    }
    for (int i = 0; i < count; ++i) {
        parent_[static_cast<std::size_t>(i)] = i;
    }
}

int DisjointSet::find(int element) {
    if (element < 0 || element >= size()) {
        throw std::out_of_range("DisjointSet::find: element out of range");
    }

    // Первый проход: ищем корень дерева
    int root = element;
    while (parent_[static_cast<std::size_t>(root)] != root) {
        root = parent_[static_cast<std::size_t>(root)];
    }

    // Второй проход: полное сжатие пути — все вершины на пути указывают на корень
    int cur = element;
    while (parent_[static_cast<std::size_t>(cur)] != root) {
        int next = parent_[static_cast<std::size_t>(cur)];
        parent_[static_cast<std::size_t>(cur)] = root;
        cur = next;
    }
    return root;
}

bool DisjointSet::unite(int a, int b) {
    int rootA = find(a);
    int rootB = find(b);
    if (rootA == rootB) {
        return false; // вершины уже в одной компоненте — ребро образует цикл
    }

    // Объединение по рангу: меньшее дерево подвешивается к большему
    if (rank_[static_cast<std::size_t>(rootA)] < rank_[static_cast<std::size_t>(rootB)]) {
        std::swap(rootA, rootB);
    }
    parent_[static_cast<std::size_t>(rootB)] = rootA;
    if (rank_[static_cast<std::size_t>(rootA)] == rank_[static_cast<std::size_t>(rootB)]) {
        ++rank_[static_cast<std::size_t>(rootA)];
    }
    --components_;
    return true;
}

bool DisjointSet::connected(int a, int b) {
    return find(a) == find(b);
}

// ============================================================================
// Реализация Graph
// ============================================================================
Graph::Graph(const DynamicArray<std::string>& vertexNames,
             const DynamicArray<int>& flatAdjMatrix)
    : n_(static_cast<int>(vertexNames.size())),
      names_(vertexNames),
      adjMatrix_(flatAdjMatrix),
      adjList_(vertexNames.size()) {
    if (adjMatrix_.size() != static_cast<std::size_t>(n_) * static_cast<std::size_t>(n_)) {
        throw std::invalid_argument("Graph: adjacency matrix size mismatch");
    }

    // Извлекаем неориентированные рёбра из верхнего треугольника матрицы смежности
    for (int i = 0; i < n_; ++i) {
        for (int j = i + 1; j < n_; ++j) {
            int w = edgeWeight(i, j);
            if (w > 0) {
                Edge e = {i, j, w};
                edges_.push_back(e);

                AdjNode toJ = {j, w};
                AdjNode toI = {i, w};
                adjList_[static_cast<std::size_t>(i)].push_back(toJ);
                adjList_[static_cast<std::size_t>(j)].push_back(toI);
            }
        }
    }
}

int Graph::edgeWeight(int u, int v) const {
    return adjMatrix_[static_cast<std::size_t>(u) * static_cast<std::size_t>(n_) +
                      static_cast<std::size_t>(v)];
}

DynamicArray<int> Graph::buildIncidenceMatrix() const {
    const std::size_t m = edges_.size();
    DynamicArray<int> inc(static_cast<std::size_t>(n_) * m, 0);
    for (std::size_t eIdx = 0; eIdx < m; ++eIdx) {
        const Edge& e = edges_[eIdx];
        inc[static_cast<std::size_t>(e.u) * m + eIdx] = 1;
        inc[static_cast<std::size_t>(e.v) * m + eIdx] = 1;
    }
    return inc;
}

DynamicArray<int> Graph::bfs(int start) const {
    DynamicArray<int> order;
    if (start < 0 || start >= n_) {
        return order;
    }

    DynamicArray<bool> visited(static_cast<std::size_t>(n_), false);
    Queue<int> q;
    visited[static_cast<std::size_t>(start)] = true;
    q.push(start);

    while (!q.empty()) {
        int v = q.front();
        q.pop();
        order.push_back(v);

        const DynamicArray<AdjNode>& adj = adjList_[static_cast<std::size_t>(v)];
        for (std::size_t i = 0; i < adj.size(); ++i) {
            int next = adj[i].to;
            if (!visited[static_cast<std::size_t>(next)]) {
                visited[static_cast<std::size_t>(next)] = true;
                q.push(next);
            }
        }
    }
    return order;
}

DynamicArray<int> Graph::dfs(int start) const {
    DynamicArray<int> order;
    if (start < 0 || start >= n_) {
        return order;
    }

    DynamicArray<bool> visited(static_cast<std::size_t>(n_), false);
    Stack<int> st;
    st.push(start);

    while (!st.empty()) {
        int v = st.top();
        st.pop();
        if (visited[static_cast<std::size_t>(v)]) {
            continue;
        }
        visited[static_cast<std::size_t>(v)] = true;
        order.push_back(v);

        // Кладём соседей в обратном порядке, чтобы порядок совпадал с рекурсивным DFS
        const DynamicArray<AdjNode>& adj = adjList_[static_cast<std::size_t>(v)];
        for (std::size_t i = adj.size(); i > 0; --i) {
            int next = adj[i - 1].to;
            if (!visited[static_cast<std::size_t>(next)]) {
                st.push(next);
            }
        }
    }
    return order;
}

DynamicArray<int> Graph::connectedComponents() const {
    DynamicArray<int> comp(static_cast<std::size_t>(n_), -1);
    int compId = 0;

    for (int start = 0; start < n_; ++start) {
        if (comp[static_cast<std::size_t>(start)] != -1) {
            continue;
        }
        Queue<int> q;
        comp[static_cast<std::size_t>(start)] = compId;
        q.push(start);
        while (!q.empty()) {
            int v = q.front();
            q.pop();
            const DynamicArray<AdjNode>& adj = adjList_[static_cast<std::size_t>(v)];
            for (std::size_t i = 0; i < adj.size(); ++i) {
                int next = adj[i].to;
                if (comp[static_cast<std::size_t>(next)] == -1) {
                    comp[static_cast<std::size_t>(next)] = compId;
                    q.push(next);
                }
            }
        }
        ++compId;
    }
    return comp;
}

bool Graph::isConnected() const {
    if (n_ == 0) {
        return false;
    }
    const std::size_t expected = static_cast<std::size_t>(n_);
    return bfs(0).size() == expected && dfs(0).size() == expected;
}

MSTResult Graph::kruskalMST() const {
    MSTResult result;
    if (n_ == 0) {
        return result;
    }

    // 1. Копируем список рёбер и сортируем устойчивой сортировкой Timsort
    DynamicArray<Edge> sortedEdges = edges_;
    timsort(sortedEdges, EdgeOrder());

    // 2. Проходим по рёбрам в порядке возрастания веса, отсекая циклы через СНМ
    DisjointSet dsu(n_);
    for (std::size_t i = 0; i < sortedEdges.size(); ++i) {
        if (static_cast<int>(result.edges.size()) == n_ - 1) {
            break;
        }
        const Edge& e = sortedEdges[i];
        bool taken = dsu.unite(e.u, e.v);
        KruskalStep step = {e, taken, dsu.componentCount()};
        result.trace.push_back(step);

        if (taken) {
            result.edges.push_back(e);
            result.totalWeight += e.weight;
        }
    }

    result.componentCount = dsu.componentCount();
    result.isSpanningTree = (static_cast<int>(result.edges.size()) == n_ - 1);
    return result;
}

Graph Graph::subgraphFromEdges(const DynamicArray<Edge>& selectedEdges) const {
    DynamicArray<int> subMatrix(static_cast<std::size_t>(n_) * static_cast<std::size_t>(n_), 0);
    for (std::size_t i = 0; i < selectedEdges.size(); ++i) {
        const Edge& e = selectedEdges[i];
        subMatrix[static_cast<std::size_t>(e.u) * static_cast<std::size_t>(n_) +
                  static_cast<std::size_t>(e.v)] = e.weight;
        subMatrix[static_cast<std::size_t>(e.v) * static_cast<std::size_t>(n_) +
                  static_cast<std::size_t>(e.u)] = e.weight;
    }
    return Graph(names_, subMatrix);
}
