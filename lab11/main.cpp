#include <algorithm>
#include <iostream>
#include <queue>
#include <stack>
#include <stdexcept>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

// представляем неориентированный граф симметричной матрицей
class Graph {
    std::vector<std::vector<int>> matrix;
    int size() const { return static_cast<int>(matrix.size()); }

    // проверяем вершину перед обращением к матрице
    void checkVertex(int vertex) const {
        if (vertex < 0 || vertex >= size()) throw std::out_of_range("Неверная вершина");
    }

    // рекурсивно углубляемся в каждую ветвь до возврата
    void visit(int vertex, std::vector<bool>& visited, std::vector<int>& order) const {
        visited[vertex] = true;
        order.push_back(vertex);
        for (int next = 0; next < size(); ++next)
            if (matrix[vertex][next] && !visited[next]) visit(next, visited, order);
    }

    // используем очередь и запоминаем предка при первом посещении
    std::vector<int> breadthFirst(int start, std::vector<int>& parent) const {
        checkVertex(start);
        std::queue<int> pending;
        std::vector<int> order;
        pending.push(start);
        parent[start] = start;
        while (!pending.empty()) {
            int vertex = pending.front();
            pending.pop();
            order.push_back(vertex);
            for (int next = 0; next < size(); ++next) {
                if (matrix[vertex][next] && parent[next] == -1) {
                    parent[next] = vertex;
                    pending.push(next);
                }
            }
        }
        return order;
    }
public:
    // создаём пустую матрицу заданного размера
    explicit Graph(int vertices) {
        if (vertices < 0) throw std::invalid_argument("Размер должен быть неотрицательным");
        matrix.assign(vertices, std::vector<int>(vertices));
    }

    // меняем обе ячейки, поскольку ребро двустороннее
    void addEdge(int first, int second) {
        checkVertex(first);
        checkVertex(second);
        matrix[first][second] = matrix[second][first] = 1;
    }
    void removeEdge(int first, int second) {
        checkVertex(first);
        checkVertex(second);
        matrix[first][second] = matrix[second][first] = 0;
    }

    // используем стек кадров, чтобы повторить порядок рекурсивного обхода
    std::vector<int> dfs(int start) const {
        checkVertex(start);
        struct Frame { int vertex, next; };
        std::stack<Frame> pending;
        std::vector<bool> visited(size());
        std::vector<int> order = {start};
        pending.push({start, 0});
        visited[start] = true;
        while (!pending.empty()) {
            Frame& frame = pending.top();
            if (frame.next == size()) {
                pending.pop();
                continue;
            }
            int next = frame.next++;
            if (matrix[frame.vertex][next] && !visited[next]) {
                visited[next] = true;
                order.push_back(next);
                pending.push({next, 0});
            }
        }
        return order;
    }

    // запускаем рекурсивный обход и обход по ширине
    std::vector<int> dfsRecursive(int start) const {
        checkVertex(start);
        std::vector<bool> visited(size());
        std::vector<int> order;
        visit(start, visited, order);
        return order;
    }
    std::vector<int> bfs(int start) const {
        std::vector<int> parent(size(), -1);
        return breadthFirst(start, parent);
    }

    // восстанавливаем кратчайший путь по предкам от цели к началу
    std::vector<int> shortestPath(int start, int finish) const {
        checkVertex(finish);
        std::vector<int> parent(size(), -1);
        breadthFirst(start, parent);
        if (parent[finish] == -1) return {};
        std::vector<int> path;
        for (int vertex = finish; vertex != start; vertex = parent[vertex])
            path.push_back(vertex);
        path.push_back(start);
        std::reverse(path.begin(), path.end());
        return path;
    }

    // начинаем новый обход для каждой ещё не посещённой компоненты
    std::vector<std::vector<int>> components() const {
        std::vector<bool> visited(size());
        std::vector<std::vector<int>> result;
        for (int vertex = 0; vertex < size(); ++vertex) {
            if (visited[vertex]) continue;
            result.emplace_back();
            visit(vertex, visited, result.back());
        }
        return result;
    }

    // выводим матрицу и список соседей для наглядной проверки
    void print() const {
        std::cout << "Матрица смежности:\n  ";
        for (int i = 0; i < size(); ++i) std::cout << i << ' ';
        std::cout << '\n';
        for (int i = 0; i < size(); ++i) {
            std::cout << i << ' ';
            for (int cell : matrix[i]) std::cout << cell << ' ';
            std::cout << '\n';
        }
        std::cout << "Связи вершин:\n";
        for (int i = 0; i < size(); ++i) {
            std::cout << i << " -> ";
            for (int j = 0; j < size(); ++j)
                if (matrix[i][j]) std::cout << j << ' ';
            std::cout << '\n';
        }
    }
};

// печатаем последовательность вершин или сообщение об отсутствии пути
void printOrder(const char* label, const std::vector<int>& order) {
    std::cout << label;
    if (order.empty()) std::cout << "нет пути";
    for (int vertex : order) std::cout << vertex << ' ';
    std::cout << '\n';
}

// используем плотный граф, затем отделяем одну вершину
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    Graph graph(6);
    for (int first = 0; first < 6; ++first)
        for (int second = first + 1; second < 6; ++second)
            if (!(first == 0 && second == 5)) graph.addEdge(first, second);

    // сравниваем порядок обходов и проверяем длину кратчайшего пути
    auto depth = graph.dfs(0);
    auto wide = graph.bfs(0);
    auto path = graph.shortestPath(0, 5);
    if (depth != std::vector<int>{0, 1, 2, 3, 4, 5} ||
        depth != graph.dfsRecursive(0) || wide != std::vector<int>{0, 1, 2, 3, 4, 5} ||
        path != std::vector<int>{0, 1, 5} || graph.components().size() != 1)
        throw std::logic_error("Ошибка обхода плотного графа");
    graph.print();
    printOrder("Итеративный DFS: ", depth);
    printOrder("Рекурсивный DFS: ", graph.dfsRecursive(0));
    printOrder("BFS: ", wide);
    printOrder("Кратчайший путь 0 -> 5: ", path);

    // проверяем несвязный граф, одиночный путь и неверную вершину
    for (int vertex = 0; vertex < 5; ++vertex) graph.removeEdge(vertex, 5);
    auto parts = graph.components();
    if (parts.size() != 2 || parts.back() != std::vector<int>{5} ||
        !graph.shortestPath(0, 5).empty() || graph.shortestPath(5, 5) != std::vector<int>{5})
        throw std::logic_error("Ошибка после удаления рёбер");
    for (const auto& part : parts) printOrder("Компонента: ", part);
    printOrder("Путь 0 -> 5 после удаления: ", graph.shortestPath(0, 5));
    Graph fork(5);
    fork.addEdge(0, 1);
    fork.addEdge(0, 2);
    fork.addEdge(1, 3);
    if (fork.dfs(0) != std::vector<int>{0, 1, 3, 2} ||
        fork.bfs(0) != std::vector<int>{0, 1, 2, 3} || !Graph(0).components().empty())
        throw std::logic_error("Ошибка обхода разреженного графа");
    bool caught = false;
    try { graph.addEdge(0, 6); } catch (const std::out_of_range&) { caught = true; }
    if (!caught) throw std::logic_error("Пропущена проверка вершины");
    std::cout << "Все проверки пройдены.\n";
}
