#include "graph.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>

namespace {

struct StringLess {
    bool operator()(const std::string& a, const std::string& b) const {
        return a < b;
    }
};

DynamicArray<std::string> splitWhitespace(const std::string& line) {
    DynamicArray<std::string> tokens;
    std::istringstream iss(line);
    std::string token;
    while (iss >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

bool parseWeightToken(const std::string& token, int& outValue) {
    if (token.empty()) {
        return false;
    }
    int value = 0;
    for (std::size_t i = 0; i < token.size(); ++i) {
        if (token[i] < '0' || token[i] > '9') {
            return false;
        }
        value = value * 10 + (token[i] - '0');
        if (value > 1023) {
            return false;
        }
    }
    outValue = value;
    return true;
}

bool readAndParseInput(std::istream& in,
                       DynamicArray<std::string>& rawLines,
                       DynamicArray<std::string>& vertexNames,
                       DynamicArray<int>& flatMatrix,
                       std::string& errorMessage) {
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') {
            line.erase(line.size() - 1);
        }
        rawLines.push_back(line);
    }

    if (rawLines.empty()) {
        errorMessage = "Error: empty input";
        return false;
    }

    vertexNames = splitWhitespace(rawLines[0]);
    const std::size_t n = vertexNames.size();
    if (n == 0) {
        errorMessage = "Error: empty input";
        return false;
    }

    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) {
            if (vertexNames[i] == vertexNames[j]) {
                errorMessage = "Error: duplicate vertex: " + vertexNames[i];
                return false;
            }
        }
    }

    if (rawLines.size() < n + 1) {
        errorMessage = "Error: invalid matrix";
        return false;
    }

    flatMatrix.assign(n * n, 0);
    for (std::size_t i = 0; i < n; ++i) {
        DynamicArray<std::string> rowTokens = splitWhitespace(rawLines[i + 1]);
        if (rowTokens.size() != n) {
            errorMessage = "Error: invalid matrix";
            return false;
        }
        for (std::size_t j = 0; j < n; ++j) {
            int w = 0;
            if (!parseWeightToken(rowTokens[j], w)) {
                errorMessage = "Error: invalid weight: " + rowTokens[j];
                return false;
            }
            flatMatrix[i * n + j] = w;
        }
    }
    return true;
}

DynamicArray<std::string> formatMSTEdges(const Graph& graph, const MSTResult& mst) {
    DynamicArray<std::string> lines;
    lines.reserve(mst.edges.size());
    for (std::size_t i = 0; i < mst.edges.size(); ++i) {
        std::string a = graph.vertexName(mst.edges[i].u);
        std::string b = graph.vertexName(mst.edges[i].v);
        if (a > b) {
            std::swap(a, b);
        }
        lines.push_back(a + " " + b);
    }
    timsort(lines, StringLess());
    return lines;
}

void printDetailedDemo(const Graph& graph, const MSTResult& mst) {
    const int n = graph.vertexCount();
    const int m = graph.edgeCount();

    std::cout << "=== 1. Хранение графа ===\n";
    std::cout << "Вершин: " << n << ", рёбер: " << m << "\n\n";

    std::cout << "Матрица смежности:\n    ";
    for (int j = 0; j < n; ++j) {
        std::cout << std::setw(4) << graph.vertexName(j);
    }
    std::cout << "\n";
    for (int i = 0; i < n; ++i) {
        std::cout << std::setw(4) << graph.vertexName(i);
        for (int j = 0; j < n; ++j) {
            std::cout << std::setw(4) << graph.edgeWeight(i, j);
        }
        std::cout << "\n";
    }

    std::cout << "\nСписки смежности:\n";
    for (int i = 0; i < n; ++i) {
        std::cout << "  " << graph.vertexName(i) << ": ";
        const DynamicArray<AdjNode>& adj = graph.neighbors(i);
        for (std::size_t k = 0; k < adj.size(); ++k) {
            if (k > 0) std::cout << ", ";
            std::cout << graph.vertexName(adj[k].to) << "(" << adj[k].weight << ")";
        }
        std::cout << "\n";
    }

    std::cout << "\nМатрица инцидентности (" << n << " x " << m << "):\n";
    DynamicArray<int> inc = graph.buildIncidenceMatrix();
    for (int i = 0; i < n; ++i) {
        std::cout << "  " << std::setw(3) << graph.vertexName(i) << ": ";
        for (int e = 0; e < m; ++e) {
            std::cout << inc[static_cast<std::size_t>(i) * static_cast<std::size_t>(m) +
                             static_cast<std::size_t>(e)] << " ";
        }
        std::cout << "\n";
    }

    std::cout << "\n=== 2. Обходы графа ===\n";
    DynamicArray<int> bfsOrder = graph.bfs(0);
    std::cout << "BFS от " << graph.vertexName(0) << ": ";
    for (std::size_t i = 0; i < bfsOrder.size(); ++i) {
        if (i > 0) std::cout << " -> ";
        std::cout << graph.vertexName(bfsOrder[i]);
    }
    std::cout << "\n";

    DynamicArray<int> dfsOrder = graph.dfs(0);
    std::cout << "DFS от " << graph.vertexName(0) << ": ";
    for (std::size_t i = 0; i < dfsOrder.size(); ++i) {
        if (i > 0) std::cout << " -> ";
        std::cout << graph.vertexName(dfsOrder[i]);
    }
    std::cout << "\n";

    Graph mstGraph = graph.subgraphFromEdges(mst.edges);
    DynamicArray<int> mstDfs = mstGraph.dfs(0);
    std::cout << "DFS по минимальному остову: ";
    for (std::size_t i = 0; i < mstDfs.size(); ++i) {
        if (i > 0) std::cout << " -> ";
        std::cout << graph.vertexName(mstDfs[i]);
    }
    std::cout << "\n";

    std::cout << "\n=== 3. Пошаговая работа алгоритма Краскала (Timsort + СНМ) ===\n";
    for (std::size_t i = 0; i < mst.trace.size(); ++i) {
        const KruskalStep& step = mst.trace[i];
        std::cout << "  Шаг " << std::setw(2) << (i + 1) << ": ребро ("
                  << graph.vertexName(step.edge.u) << ", "
                  << graph.vertexName(step.edge.v) << "), вес="
                  << std::setw(4) << step.edge.weight << " -> "
                  << (step.accepted ? "ВЗЯТО     " : "ЦИКЛ (пропуск)")
                  << " | компонент: " << step.componentsAfter << "\n";
    }

    std::cout << "\n=== 4. Итоговый минимальный остов ===\n";
    DynamicArray<std::string> formatted = formatMSTEdges(graph, mst);
    for (std::size_t i = 0; i < formatted.size(); ++i) {
        std::cout << formatted[i] << "\n";
    }
    std::cout << "Суммарный вес: " << mst.totalWeight << "\n";
}

} // namespace

int main(int argc, char* argv[]) {
    bool demoMode = false;
    std::string inputPath;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--demo" || arg == "--verbose") {
            demoMode = true;
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Использование:\n"
                      << "  " << argv[0] << "                  чтение из stdin (формат test.py)\n"
                      << "  " << argv[0] << " --demo [файл]    подробный отчёт по шагам алгоритма\n";
            return 0;
        } else {
            inputPath = arg;
        }
    }

    std::ifstream fileStream;
    std::istream* input = &std::cin;
    if (!inputPath.empty()) {
        fileStream.open(inputPath.c_str());
        if (!fileStream.is_open()) {
            std::cerr << "Error: cannot open file: " << inputPath << "\n";
            return 1;
        }
        input = &fileStream;
    }

    DynamicArray<std::string> rawLines;
    DynamicArray<std::string> vertexNames;
    DynamicArray<int> flatMatrix;
    std::string errorMessage;

    if (!readAndParseInput(*input, rawLines, vertexNames, flatMatrix, errorMessage)) {
        std::cerr << errorMessage << "\n";
        return 1;
    }

    Graph graph(vertexNames, flatMatrix);
    MSTResult mst = graph.kruskalMST();

    if (!graph.isConnected() || !mst.isSpanningTree) {
        std::cerr << "Error: graph is disconnected\n";
        return 1;
    }

    if (demoMode) {
        printDetailedDemo(graph, mst);
        return 0;
    }

    // Стандартный контракт вывода для автопроверки test.py:
    // эхо строк ввода + пустая строка + отсортированные рёбра остова + суммарный вес
    const std::size_t n = vertexNames.size();
    for (std::size_t i = 0; i <= n; ++i) {
        std::cout << rawLines[i] << "\n";
    }
    std::cout << "\n";

    DynamicArray<std::string> formatted = formatMSTEdges(graph, mst);
    for (std::size_t i = 0; i < formatted.size(); ++i) {
        std::cout << formatted[i] << "\n";
    }
    std::cout << mst.totalWeight << "\n";

    return 0;
}
