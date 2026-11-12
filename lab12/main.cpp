#include <algorithm>
#include <chrono>
#include <functional>
#include <iomanip>
#include <iostream>
#include <queue>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

// храним для каждой вершины исходящие рёбра и их веса
struct Edge { int to, weight; };
using Graph = std::vector<std::vector<Edge>>;
constexpr long long infinity = 1LL << 60;
struct SingleSource {
    std::vector<long long> distance;
    std::vector<int> parent;
};
struct AllPairs {
    std::vector<std::vector<long long>> distance;
    std::vector<std::vector<int>> next;
};

// дейкстра обрабатывает ближайшую вершину и пропускает устаревшие записи
SingleSource dijkstra(const Graph& graph, int start) {
    int size = static_cast<int>(graph.size());
    if (start < 0 || start >= size) throw std::out_of_range("Неверная стартовая вершина");
    for (const auto& edges : graph)
        for (const Edge& edge : edges)
            if (edge.weight < 0) throw std::invalid_argument("Дейкстре нужны неотрицательные веса");
    SingleSource result{std::vector<long long>(size, infinity), std::vector<int>(size, -1)};
    using Item = std::pair<long long, int>;
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> pending;
    result.distance[start] = 0;
    pending.push({0, start});
    while (!pending.empty()) {
        auto [distance, vertex] = pending.top();
        pending.pop();
        if (distance != result.distance[vertex]) continue;
        // при улучшении пути запоминаем последнюю вершину перед целью
        for (const Edge& edge : graph[vertex]) {
            long long candidate = distance + edge.weight;
            if (candidate < result.distance[edge.to]) {
                result.distance[edge.to] = candidate;
                result.parent[edge.to] = vertex;
                pending.push({candidate, edge.to});
            }
        }
    }
    return result;
}

// флоид–уоршелл по очереди разрешает каждую вершину как промежуточную
AllPairs floydWarshall(const Graph& graph) {
    int size = static_cast<int>(graph.size());
    AllPairs result{std::vector<std::vector<long long>>(size, std::vector<long long>(size, infinity)),
                    std::vector<std::vector<int>>(size, std::vector<int>(size, -1))};
    for (int vertex = 0; vertex < size; ++vertex) {
        result.distance[vertex][vertex] = 0;
        result.next[vertex][vertex] = vertex;
        for (const Edge& edge : graph[vertex]) {
            if (edge.weight < result.distance[vertex][edge.to]) {
                result.distance[vertex][edge.to] = edge.weight;
                result.next[vertex][edge.to] = edge.to;
            }
        }
    }
    // при улучшении сохраняем первый шаг найденного маршрута
    for (int middle = 0; middle < size; ++middle)
        for (int from = 0; from < size; ++from)
            for (int to = 0; to < size; ++to) {
                if (result.distance[from][middle] == infinity || result.distance[middle][to] == infinity)
                    continue;
                long long candidate = result.distance[from][middle] + result.distance[middle][to];
                if (candidate < result.distance[from][to]) {
                    result.distance[from][to] = candidate;
                    result.next[from][to] = result.next[from][middle];
                }
            }
    for (int vertex = 0; vertex < size; ++vertex)
        if (result.distance[vertex][vertex] < 0) throw std::domain_error("Обнаружен отрицательный цикл");
    return result;
}

// собираем путь дейкстры по предкам от цели к источнику
std::vector<int> pathDijkstra(const SingleSource& result, int finish) {
    if (result.distance.at(finish) == infinity) return {};
    std::vector<int> path;
    for (int vertex = finish; vertex != -1; vertex = result.parent[vertex]) path.push_back(vertex);
    std::reverse(path.begin(), path.end());
    return path;
}

// восстанавливаем путь флойда по первому шагу к цели
std::vector<int> pathFloyd(const AllPairs& result, int start, int finish) {
    if (result.next.at(start).at(finish) == -1) return {};
    std::vector<int> path = {start};
    while (start != finish) {
        start = result.next[start][finish];
        path.push_back(start);
    }
    return path;
}

// радиус равен наименьшему из максимальных исходящих расстояний
long long radius(const AllPairs& result) {
    long long value = infinity;
    for (const auto& row : result.distance)
        value = std::min(value, *std::max_element(row.begin(), row.end()));
    return value;
}

// добавляем кольцо для достижимости и случайные направленные рёбра
Graph generate(int size, std::mt19937& random) {
    Graph graph(size);
    std::uniform_int_distribution<int> weight(1, 25);
    for (int from = 0; from < size; ++from) {
        int next = (from + 1) % size;
        graph[from].push_back({next, weight(random)});
        for (int to = 0; to < size; ++to)
            if (to != from && to != next && random() % 5 == 0)
                graph[from].push_back({to, weight(random)});
    }
    return graph;
}

// печатаем восстановленный маршрут
void printPath(const std::vector<int>& path) {
    if (path.empty()) std::cout << "пути нет";
    for (std::size_t i = 0; i < path.size(); ++i)
        std::cout << (i ? " -> " : "") << path[i];
    std::cout << '\n';
}

// сверяем расстояния, проверяем границы и измеряем время на одинаковых графах
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    Graph small = {{{1, 2}, {2, 9}}, {{2, 3}}, {}, {}};
    auto one = dijkstra(small, 0);
    auto all = floydWarshall(small);
    if (one.distance != all.distance[0] || pathDijkstra(one, 2) != std::vector<int>{0, 1, 2} ||
        pathFloyd(all, 0, 2) != std::vector<int>{0, 1, 2} || !pathFloyd(all, 2, 0).empty() ||
        !pathDijkstra(one, 3).empty() || radius(all) != infinity)
        throw std::logic_error("Ошибка маршрута на малом графе");
    Graph negative = {{{1, -2}}, {{0, 1}}};
    bool rejectedWeight = false, rejectedCycle = false;
    try { dijkstra(negative, 0); } catch (const std::invalid_argument&) { rejectedWeight = true; }
    try { floydWarshall(negative); } catch (const std::domain_error&) { rejectedCycle = true; }
    if (!rejectedWeight || !rejectedCycle) throw std::logic_error("Ошибка проверки отрицательных весов");

    // показываем маршрут между двумя вершинами и радиус для двадцати вершин
    std::mt19937 random(42);
    Graph sample = generate(20, random);
    int start = std::uniform_int_distribution<int>(0, 19)(random);
    int finish = (start + 7) % 20;
    one = dijkstra(sample, start);
    all = floydWarshall(sample);
    if (one.distance != all.distance[start]) throw std::logic_error("Расстояния не совпали");
    std::cout << "Старт " << start << ", цель " << finish << ", расстояние " << one.distance[finish] << '\n';
    std::cout << "Путь Дейкстры: ";
    printPath(pathDijkstra(one, finish));
    std::cout << "Путь Флойда–Уоршелла: ";
    printPath(pathFloyd(all, start, finish));
    std::cout << "Радиус: " << radius(all) << '\n';

    // считаем среднее время пяти запусков без генерации и вывода
    using Clock = std::chrono::steady_clock;
    using Time = std::chrono::duration<double, std::micro>;
    std::cout << "V | Дейкстра, мкс | Флойд–Уоршелл, мкс\n" << std::fixed << std::setprecision(2);
    for (int size : {10, 20, 50, 100}) {
        Graph graph = generate(size, random);
        double dijkstraTime = 0, floydTime = 0;
        for (int repeat = 0; repeat < 5; ++repeat) {
            auto begin = Clock::now();
            auto distances = dijkstra(graph, 0);
            auto middle = Clock::now();
            auto pairs = floydWarshall(graph);
            auto end = Clock::now();
            if (distances.distance != pairs.distance[0]) throw std::logic_error("Расстояния не совпали");
            dijkstraTime += Time(middle - begin).count();
            floydTime += Time(end - middle).count();
        }
        std::cout << size << " | " << dijkstraTime / 5 << " | " << floydTime / 5 << '\n';
    }
    std::cout << "Все проверки пройдены.\n";
}
