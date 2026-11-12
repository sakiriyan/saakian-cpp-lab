#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <memory>
#include <numeric>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

// узел хранит ключ, высоту и два поддерева
struct Node {
    int key, height = 1;
    std::unique_ptr<Node> left, right;
    explicit Node(int value) : key(value) {}
};
using Tree = std::unique_ptr<Node>;

// высота пустой ветви равна нулю, баланс считаем слева направо
int height(const Tree& node) { return node ? node->height : 0; }
int balance(const Tree& node) { return height(node->left) - height(node->right); }
void update(Tree& node) { node->height = 1 + std::max(height(node->left), height(node->right)); }

// малые повороты поднимают ребёнка на место корня поддерева
void rotateLeft(Tree& node) {
    Tree top = std::move(node->right);
    node->right = std::move(top->left);
    update(node);
    top->left = std::move(node);
    update(top);
    node = std::move(top);
}
void rotateRight(Tree& node) {
    Tree top = std::move(node->left);
    node->left = std::move(top->right);
    update(node);
    top->right = std::move(node);
    update(top);
    node = std::move(top);
}

// при изгибе ветви сначала поворачиваем ребёнка, затем корень
void rebalance(Tree& node) {
    update(node);
    if (balance(node) > 1) {
        if (balance(node->left) < 0) rotateLeft(node->left);
        rotateRight(node);
    } else if (balance(node) < -1) {
        if (balance(node->right) > 0) rotateRight(node->right);
        rotateLeft(node);
    }
}

// после вставки исправляем баланс на пути к корню
void insertAvl(Tree& node, int key) {
    if (!node) {
        node = std::make_unique<Node>(key);
        return;
    }
    if (key < node->key) insertAvl(node->left, key);
    else if (key > node->key) insertAvl(node->right, key);
    else return;
    rebalance(node);
}

// при двух детях заменяем ключ минимумом правого поддерева
bool removeAvl(Tree& node, int key) {
    if (!node) return false;
    if (key < node->key) {
        if (!removeAvl(node->left, key)) return false;
    } else if (key > node->key) {
        if (!removeAvl(node->right, key)) return false;
    } else if (!node->left || !node->right) {
        Tree child = node->left ? std::move(node->left) : std::move(node->right);
        node = std::move(child);
    } else {
        const Node* successor = node->right.get();
        while (successor->left) successor = successor->left.get();
        node->key = successor->key;
        removeAvl(node->right, node->key);
    }
    if (node) rebalance(node);
    return true;
}

// обычное дерево поиска вставляет ключ без поворотов
void insertBst(Tree& root, int key) {
    Tree* position = &root;
    while (*position) {
        if (key == (*position)->key) return;
        position = key < (*position)->key ? &(*position)->left : &(*position)->right;
    }
    *position = std::make_unique<Node>(key);
}

// поиск одинаков для обычного дерева и авл
bool contains(const Tree& root, int key) {
    const Node* node = root.get();
    while (node) {
        if (key == node->key) return true;
        node = key < node->key ? node->left.get() : node->right.get();
    }
    return false;
}

// печатаем дерево боком, чтобы видеть правые и левые ветви
void printTree(const Tree& node, int depth = 0) {
    if (!node) return;
    printTree(node->right, depth + 1);
    std::cout << std::string(depth * 4, ' ') << node->key
              << " [высота " << node->height << ", баланс " << balance(node) << "]\n";
    printTree(node->left, depth + 1);
}

// индексируем строчные и прописные латинские буквы отдельно
class Trie {
    struct Letter {
        std::unique_ptr<Letter> children[52];
        bool word = false;
    };
    Letter root;
    static int index(char ch) {
        if (ch >= 'a' && ch <= 'z') return ch - 'a';
        if (ch >= 'A' && ch <= 'Z') return ch - 'A' + 26;
        throw std::invalid_argument("Допускаются только латинские буквы");
    }
    // проверяем слово целиком перед изменением дерева
    static void validate(const std::string& word) {
        for (char ch : word) index(ch);
    }
    // после удаления конца слова освобождаем пустые ветви
    static bool erase(Letter& node, const std::string& word, std::size_t pos) {
        if (pos == word.size()) {
            if (!node.word) return false;
            node.word = false;
            return true;
        }
        auto& next = node.children[index(word[pos])];
        if (!next || !erase(*next, word, pos + 1)) return false;
        if (!next->word && std::none_of(std::begin(next->children), std::end(next->children),
                                        [](const auto& child) { return child != nullptr; }))
            next.reset();
        return true;
    }
public:
    // вставка создаёт только недостающие ветви
    void insert(const std::string& word) {
        validate(word);
        Letter* node = &root;
        for (char ch : word) {
            auto& next = node->children[index(ch)];
            if (!next) next = std::make_unique<Letter>();
            node = next.get();
        }
        node->word = true;
    }
    // поиск проверяет отметку полного слова после последней буквы
    bool contains(const std::string& word) const {
        validate(word);
        const Letter* node = &root;
        for (char ch : word) {
            node = node->children[index(ch)].get();
            if (!node) return false;
        }
        return node->word;
    }
    // удаление сохраняет слова с общим префиксом
    bool remove(const std::string& word) {
        validate(word);
        return erase(root, word, 0);
    }
};

// проверяем порядок ключей, высоты и баланс после изменений
int verifyAvl(const Tree& node, long long low, long long high, std::vector<int>& keys) {
    if (!node) return 0;
    if (node->key <= low || node->key >= high) throw std::logic_error("Неверный порядок ключей");
    int left = verifyAvl(node->left, low, node->key, keys);
    keys.push_back(node->key);
    int right = verifyAvl(node->right, node->key, high, keys);
    if (left - right < -1 || left - right > 1 || height(node) != 1 + std::max(left, right))
        throw std::logic_error("Неверный баланс");
    return height(node);
}

// сравниваем содержимое авл со стандартным множеством
void testAvl() {
    Tree tree;
    std::set<int> expected;
    std::mt19937 random(15);
    for (int step = 0; step < 1500; ++step) {
        int key = static_cast<int>(random() % 101);
        if (random() % 2 == 0) {
            insertAvl(tree, key);
            expected.insert(key);
        } else if (removeAvl(tree, key) != (expected.erase(key) != 0)) {
            throw std::logic_error("Неверный результат удаления");
        }
        std::vector<int> keys;
        verifyAvl(tree, -1000, 1000, keys);
        if (!std::equal(keys.begin(), keys.end(), expected.begin(), expected.end()))
            throw std::logic_error("Неверное содержимое");
    }
}

// измеряем отдельно вставку и поиск по одним и тем же ключам
void measure(const std::vector<int>& keys, const char* order, bool avl) {
    Tree root;
    auto start = std::chrono::steady_clock::now();
    for (int key : keys) {
        if (avl) insertAvl(root, key);
        else insertBst(root, key);
    }
    auto inserted = std::chrono::steady_clock::now();
    int found = 0;
    for (int key : keys) {
        found += contains(root, key);
        found += contains(root, -key - 1);
    }
    auto finished = std::chrono::steady_clock::now();
    if (found != static_cast<int>(keys.size())) throw std::logic_error("Неверный результат поиска");
    using Time = std::chrono::duration<double, std::micro>;
    std::cout << keys.size() << " | " << order << " | " << (avl ? "AVL" : "BST")
              << " | " << Time(inserted - start).count() << " | " << Time(finished - inserted).count() << '\n';
}

// показываем поворот, удаление, работу с регистром и результаты сравнения
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    testAvl();
    Tree tree;
    for (int key : {30, 20, 10, 25, 28, 40, 35}) insertAvl(tree, key);
    std::cout << "AVL после вставок:\n";
    printTree(tree);
    if (!contains(tree, 25) || !removeAvl(tree, 30) || contains(tree, 30))
        throw std::logic_error("Ошибка демонстрации AVL");
    std::cout << "\nAVL после удаления 30:\n";
    printTree(tree);
    Trie dictionary;
    for (const char* word : {"Cat", "Cats", "cat"}) dictionary.insert(word);
    if (!dictionary.contains("Cat") || dictionary.contains("CAT") ||
        !dictionary.remove("Cat") || dictionary.remove("Cat") ||
        !dictionary.contains("Cats") || !dictionary.contains("cat"))
        throw std::logic_error("Ошибка проверки Trie");
    std::cout << "\nПосле удаления Cat: Cat отсутствует, Cats и cat сохранены.\n";
    std::cout << "N | порядок | дерево | вставка, мкс | поиск, мкс\n";
    std::mt19937 random(42);
    std::cout << std::fixed << std::setprecision(2);
    for (int size : {1000, 5000, 10000}) {
        std::vector<int> keys(size);
        std::iota(keys.begin(), keys.end(), 0);
        measure(keys, "по возрастанию", false);
        measure(keys, "по возрастанию", true);
        std::shuffle(keys.begin(), keys.end(), random);
        measure(keys, "случайный", false);
        measure(keys, "случайный", true);
    }
    std::cout << "Все проверки пройдены.\n";
}
