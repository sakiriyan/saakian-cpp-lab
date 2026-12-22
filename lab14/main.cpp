#include <algorithm>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

using Table = std::vector<std::vector<int>>;

struct Item {
    int weight;
    int value;
};

struct Backpack {
    int value;
    std::vector<int> chosen;
    Table table;
};

// заполняем таблицу по весу и допустимому числу предметов
Backpack pack(const std::vector<Item>& items, int capacity, int limit) {
    Table best(limit + 1, std::vector<int>(capacity + 1));
    std::vector<std::vector<std::vector<bool>>> took(
        items.size(), std::vector<std::vector<bool>>(limit + 1, std::vector<bool>(capacity + 1)));
    for (std::size_t i = 0; i < items.size(); ++i) {
        const auto [weight, value] = items[i];
        for (int count = limit; count > 0; --count) {
            for (int room = capacity; room >= weight; --room) {
                int candidate = best[count - 1][room - weight] + value;
                if (candidate > best[count][room]) {
                    best[count][room] = candidate;
                    took[i][count][room] = true;
                }
            }
        }
    }

    // возвращаемся по решениям в порядке обработки предметов
    Backpack result{best[limit][capacity], {}, best};
    for (int i = static_cast<int>(items.size()) - 1; i >= 0 && limit > 0; --i) {
        if (took[i][limit][capacity]) {
            result.chosen.push_back(i);
            capacity -= items[i].weight;
            --limit;
        }
    }
    std::reverse(result.chosen.begin(), result.chosen.end());
    return result;
}

struct Common {
    std::string sequence;
    Table table;
};

// ограничиваем длину в классическом переходе lcs
Common lcs(const std::string& first, const std::string& second, int limit) {
    Table length(first.size() + 1, std::vector<int>(second.size() + 1));
    for (std::size_t i = 1; i <= first.size(); ++i) {
        for (std::size_t j = 1; j <= second.size(); ++j) {
            if (first[i - 1] == second[j - 1])
                length[i][j] = std::min(limit, length[i - 1][j - 1] + 1);
            else
                length[i][j] = std::max(length[i - 1][j], length[i][j - 1]);
        }
    }

    // при равенстве сначала пробуем сохранить длину без текущего символа
    std::size_t i = first.size(), j = second.size();
    std::string sequence;
    while (i > 0 && j > 0 && length[i][j] > 0) {
        if (length[i][j] == length[i - 1][j]) --i;
        else if (length[i][j] == length[i][j - 1]) --j;
        else {
            sequence.push_back(first[i - 1]);
            --i;
            --j;
        }
    }
    std::reverse(sequence.begin(), sequence.end());
    return {sequence, length};
}

// показываем числовые таблицы и восстановленные решения
void printTable(const Table& table) {
    for (const auto& row : table) {
        for (int value : row) std::cout << std::setw(3) << value;
        std::cout << '\n';
    }
}

void show(const Backpack& bag, const Common& common) {
    std::cout << "Рюкзак. Максимальная ценность: " << bag.value << "\nНомера предметов (с нуля):";
    for (int item : bag.chosen) std::cout << ' ' << item;
    std::cout << "\nТаблица ДП (лимит предметов × вместимость):\n";
    printTable(bag.table);
    std::cout << "\nДлина LCS: " << common.sequence.size() << "\nLCS: "
              << common.sequence << "\nТаблица ДП по префиксам строк:\n";
    printTable(common.table);
}

// читаем данные из клавиатуры в режиме --input
void runInput() {
    int count, capacity, limit, lengthLimit;
    std::cout << "Введите число предметов, вместимость и лимит предметов: ";
    if (!(std::cin >> count >> capacity >> limit) || count < 0 || count > 60 ||
        capacity < 0 || capacity > 100 || limit < 0)
        throw std::invalid_argument("Допустимо до 60 предметов и до 100 единиц веса");
    std::vector<Item> items(count);
    std::cout << "Введите вес и ценность каждого предмета:\n";
    for (auto& item : items)
        if (!(std::cin >> item.weight >> item.value) || item.weight < 0 ||
            item.value < 0 || item.value > 1000000)
            throw std::invalid_argument("Вес и ценность должны быть неотрицательными");
    std::string first, second;
    std::cin.ignore(10000, '\n');
    std::cout << "Введите две строки ASCII, каждую на своей строке, затем лимит LCS:\n";
    if (!std::getline(std::cin, first) || !std::getline(std::cin, second) ||
        !(std::cin >> lengthLimit) || lengthLimit < 0 || first.size() > 80 || second.size() > 80)
        throw std::invalid_argument("Неверные строки или лимит LCS");
    for (unsigned char ch : first + second)
        if (ch > 127) throw std::invalid_argument("В этом варианте ввод строк в ASCII");
    show(pack(items, capacity, std::min(limit, count)), lcs(first, second, lengthLimit));
}

// запускаем пример из задания с дополнительными ограничениями варианта
int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    try {
        if (argc > 1 && std::string(argv[1]) == "--input") {
            runInput();
            return 0;
        }
        const std::vector<Item> items{{2, 3}, {3, 4}, {4, 5}, {5, 8}};
        const auto bag = pack(items, 10, 2);
        const auto common = lcs("ABCBDAB", "BDCABA", 3);
        if (bag.value != 13 || bag.chosen != std::vector<int>{2, 3} ||
            common.sequence.size() != 3 || lcs("ABC", "ABC", 0).sequence != "" ||
            pack(items, 10, 0).value != 0)
            throw std::logic_error("Ошибка контрольного примера");
        std::cout << "Лабораторная № 14. Рюкзак K = 2, предел LCS = 3\n\n";
        show(bag, common);
        std::cout << "Все проверки пройдены.\n";
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
