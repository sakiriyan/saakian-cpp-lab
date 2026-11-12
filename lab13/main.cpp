#include <algorithm>
#include <chrono>
#include <functional>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <queue>
#include <random>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

// ребро хранит номера двух городов и стоимость дороги
struct Edge { int from, to, cost; };
struct Forest {
    std::vector<Edge> roads;
    long long cost = 0;
    int components = 0;
};
using Adjacency = std::vector<std::vector<std::pair<int, int>>>;

// строим список соседей из неориентированных рёбер
Adjacency makeAdjacency(int size, const std::vector<Edge>& roads) {
    Adjacency graph(size);
    for (const Edge& road : roads) {
        graph.at(road.from).push_back({road.to, road.cost});
        graph.at(road.to).push_back({road.from, road.cost});
    }
    return graph;
}

// система непересекающихся множеств хранит родителя и размер группы
class DSU {
    std::vector<int> parent, count;
public:
    explicit DSU(int size) : parent(size), count(size, 1) {
        std::iota(parent.begin(), parent.end(), 0);
    }
    // сжимаем путь при поиске представителя компоненты
    int find(int vertex) {
        if (parent[vertex] != vertex) parent[vertex] = find(parent[vertex]);
        return parent[vertex];
    }
    // присоединяем меньшую компоненту к большей
    bool unite(int first, int second) {
        first = find(first);
        second = find(second);
        if (first == second) return false;
        if (count[first] < count[second]) std::swap(first, second);
        parent[second] = first;
        count[first] += count[second];
        return true;
    }
};

// прим выбирает самое дешёвое ребро к ещё не подключённой вершине
Forest prim(const Adjacency& graph) {
    using Candidate = std::tuple<int, int, int>;
    std::priority_queue<Candidate, std::vector<Candidate>, std::greater<Candidate>> pending;
    std::vector<bool> used(graph.size());
    Forest result;
    for (int start = 0; start < static_cast<int>(graph.size()); ++start) {
        if (used[start]) continue;
        ++result.components;
        pending.push({0, -1, start});
        while (!pending.empty()) {
            auto [cost, from, to] = pending.top();
            pending.pop();
            if (used[to]) continue;
            used[to] = true;
            if (from != -1) {
                result.roads.push_back({from, to, cost});
                result.cost += cost;
            }
            for (auto [next, weight] : graph[to])
                if (!used[next]) pending.push({weight, to, next});
        }
    }
    return result;
}

// краскал сортирует рёбра и добавляет только те, что соединяют разные группы
Forest kruskal(int size, std::vector<Edge> roads) {
    std::sort(roads.begin(), roads.end(), [](const Edge& first, const Edge& second) {
        return std::tie(first.cost, first.from, first.to) < std::tie(second.cost, second.from, second.to);
    });
    DSU sets(size);
    Forest result;
    result.components = size;
    for (const Edge& road : roads) {
        if (!sets.unite(road.from, road.to)) continue;
        result.roads.push_back(road);
        result.cost += road.cost;
        --result.components;
        if (result.components == 1) break;
    }
    return result;
}

// сверяем стоимость, число компонент и отсутствие циклов
void check(int size, const Forest& first, const Forest& second) {
    if (first.cost != second.cost || first.components != second.components)
        throw std::logic_error("Результаты алгоритмов различаются");
    for (const Forest* result : {&first, &second}) {
        DSU sets(size);
        if (static_cast<int>(result->roads.size()) != size - result->components)
            throw std::logic_error("Неверное количество рёбер");
        for (const Edge& road : result->roads)
            if (!sets.unite(road.from, road.to)) throw std::logic_error("В результате найден цикл");
    }
}

// показываем дороги в порядке выбора и группы городов при несвязности
void show(const char* label, const Forest& result, int size) {
    std::cout << label << '\n';
    std::cout << (result.components == 1 ? "Минимальная стоимость: " : "Стоимость остовного леса: ")
              << result.cost << '\n';
    for (const Edge& road : result.roads)
        std::cout << road.from << " — " << road.to << " (" << road.cost << ")\n";
    if (result.components <= 1) return;
    std::cout << "Соединить все города нельзя. Компоненты:\n";
    DSU sets(size);
    for (const Edge& road : result.roads) sets.unite(road.from, road.to);
    std::vector<std::vector<int>> groups(size);
    for (int city = 0; city < size; ++city) groups[sets.find(city)].push_back(city);
    for (const auto& group : groups) {
        if (group.empty()) continue;
        for (int city : group) std::cout << city << ' ';
        std::cout << '\n';
    }
}

// читаем пользовательский граф в формате число городов, число дорог, список рёбер
int readRoads(std::vector<Edge>& roads) {
    int size, count;
    if (!(std::cin >> size >> count) || size <= 0 || count < 0)
        throw std::invalid_argument("Неверное число городов или дорог");
    for (int i = 0; i < count; ++i) {
        Edge road{};
        if (!(std::cin >> road.from >> road.to >> road.cost) || road.from < 0 || road.from >= size ||
            road.to < 0 || road.to >= size || road.from == road.to)
            throw std::invalid_argument("Неверные данные дороги");
        roads.push_back(road);
    }
    return size;
}

// создаём связный граф с цепочкой и случайными дополнительными дорогами
std::vector<Edge> generate(int size, std::mt19937& random) {
    std::vector<Edge> roads;
    std::uniform_int_distribution<int> cost(1, 1000), city(0, size - 1);
    for (int i = 1; i < size; ++i) roads.push_back({i - 1, i, cost(random)});
    for (int i = 0; i < size * 4; ++i) {
        int first = city(random), second = city(random);
        if (first != second) roads.push_back({first, second, cost(random)});
    }
    return roads;
}

// демонстрируем прикладную задачу и сравниваем время построения остовов
int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    try {
        if (argc > 1 && std::string(argv[1]) == "--input") {
            std::vector<Edge> roads;
            int cities = readRoads(roads);
            auto first = prim(makeAdjacency(cities, roads));
            auto second = kruskal(cities, roads);
            check(cities, first, second);
            show("Прим. Дороги в порядке добавления:", first, cities);
            show("Краскал. Выбранные дороги:", second, cities);
            return 0;
        }

        // пример из методички с городами, пронумерованными от нуля
        std::vector<Edge> sample = {{0, 1, 4}, {0, 2, 3}, {1, 2, 2}, {1, 3, 2},
                                    {2, 4, 3}, {3, 4, 5}, {4, 5, 5}};
        auto first = prim(makeAdjacency(6, sample));
        auto second = kruskal(6, sample);
        check(6, first, second);
        if (first.cost != 15 || first.components != 1) throw std::logic_error("Ошибка примера");
        show("Прим. Дороги в порядке добавления:", first, 6);
        show("Краскал. Выбранные дороги:", second, 6);
        sample.pop_back();
        first = prim(makeAdjacency(6, sample));
        second = kruskal(6, sample);
        check(6, first, second);
        if (first.components != 2 || first.cost != 10) throw std::logic_error("Ошибка остовного леса");
        show("Пример несвязного графа:", first, 6);

        // измеряем алгоритмы на подготовленных графах, включая сортировку рёбер
        using Clock = std::chrono::steady_clock;
        using Time = std::chrono::duration<double, std::micro>;
        std::mt19937 random(42);
        std::cout << "V | E | Прим, мкс | Краскал, мкс | вес\n" << std::fixed << std::setprecision(2);
        for (int size : {100, 500, 1000}) {
            auto roads = generate(size, random);
            auto graph = makeAdjacency(size, roads);
            double primTime = 0, kruskalTime = 0;
            for (int repeat = 0; repeat < 5; ++repeat) {
                auto copy = roads;
                auto begin = Clock::now();
                first = prim(graph);
                auto middle = Clock::now();
                second = kruskal(size, std::move(copy));
                auto end = Clock::now();
                check(size, first, second);
                primTime += Time(middle - begin).count();
                kruskalTime += Time(end - middle).count();
            }
            std::cout << size << " | " << roads.size() << " | " << primTime / 5
                      << " | " << kruskalTime / 5 << " | " << first.cost << '\n';
        }
        std::cout << "Все проверки пройдены.\n";
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
