#include <algorithm>
#include <cctype>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

// для каждой позиции находим длину наибольшей границы префикса
std::vector<std::size_t> prefix(const std::string& pattern) {
    std::vector<std::size_t> pi(pattern.size());
    for (std::size_t i = 1; i < pattern.size(); ++i) {
        std::size_t matched = pi[i - 1];
        while (matched > 0 && pattern[i] != pattern[matched]) matched = pi[matched - 1];
        if (pattern[i] == pattern[matched]) ++matched;
        pi[i] = matched;
    }
    return pi;
}

// ищем все вхождения, в том числе перекрывающиеся
std::vector<std::size_t> search(const std::string& text, const std::string& pattern) {
    if (pattern.empty()) throw std::invalid_argument("Образец не должен быть пустым");
    const auto pi = prefix(pattern);
    std::vector<std::size_t> found;
    std::size_t matched = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        while (matched > 0 && text[i] != pattern[matched]) matched = pi[matched - 1];
        if (text[i] == pattern[matched]) ++matched;
        if (matched == pattern.size()) {
            found.push_back(i + 1 - matched);
            matched = pi[matched - 1];
        }
    }
    return found;
}

using WordCount = std::pair<std::string, int>;

// считаем латинские слова без учёта регистра и сортируем по частоте
std::vector<WordCount> topWords(const std::string& text, std::size_t limit) {
    std::map<std::string, int> counts;
    std::string word;
    for (unsigned char ch : text + ' ') {
        if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z')) {
            word.push_back(static_cast<char>(std::tolower(ch)));
        } else if (!word.empty()) {
            ++counts[word];
            word.clear();
        }
    }
    std::vector<WordCount> result(counts.begin(), counts.end());
    std::sort(result.begin(), result.end(), [](const WordCount& first, const WordCount& second) {
        if (first.second != second.second) return first.second > second.second;
        return first.first < second.first;
    });
    result.resize(std::min(limit, result.size()));
    return result;
}

// запускаем кмп отдельно для каждого образца и показываем топ слов
void show(const std::string& text, const std::vector<std::string>& patterns, std::size_t limit) {
    std::cout << "Текст: " << text << "\nВхождения (байтовые позиции с нуля):\n";
    for (const auto& pattern : patterns) {
        std::cout << pattern << " →";
        const auto found = search(text, pattern);
        if (found.empty()) std::cout << " нет вхождений";
        for (auto pos : found) std::cout << ' ' << pos;
        std::cout << '\n';
    }
    std::cout << "\nТоп " << limit << " слов:\n";
    for (const auto& [word, count] : topWords(text, limit))
        std::cout << word << ": " << count << '\n';
}

// читаем текст, список образцов и размер рейтинга с клавиатуры
void runInput() {
    std::string text;
    int count, limit;
    std::cout << "Введите текст и на следующей строке число образцов:\n";
    if (!std::getline(std::cin, text) || !(std::cin >> count) || count < 1 || count > 100)
        throw std::invalid_argument("Число образцов должно быть от 1 до 100");
    std::string line;
    std::getline(std::cin, line);
    std::vector<std::string> patterns(count);
    std::cout << "Введите по одному образцу на строку, затем число K:\n";
    for (auto& pattern : patterns)
        if (!std::getline(std::cin, pattern) || pattern.empty())
            throw std::invalid_argument("Образец не должен быть пустым");
    if (!(std::cin >> limit) || limit < 0) throw std::invalid_argument("Неверное K");
    show(text, patterns, limit);
}

// проверяем перекрытие, отсутствие образца и порядок при равной частоте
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
        if (search("aaaa", "aa") != std::vector<std::size_t>{0, 1, 2} ||
            !search("abc", "xyz").empty() ||
            topWords("pear, Pear; Apple.", 2) != std::vector<WordCount>{{"pear", 2}, {"apple", 1}} ||
            topWords("pear apple", 1) != std::vector<WordCount>{{"apple", 1}})
            throw std::logic_error("Ошибка контрольного примера");
        const std::string text = "apple banana apple, banana pear apple.";
        std::cout << "Лабораторная № 15. КМП и STL\n\n";
        show(text, {"apple", "banana", "ana", "plum"}, 3);
        std::cout << "\nВсе проверки пройдены.\n";
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
