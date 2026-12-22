#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

// базовый товар хранит общие поля, классы задают способ доставки
class Product {
public:
    int id, price, stock;
    std::string name;

    Product(int id, std::string name, int price, int stock)
        : id(id), price(price), stock(stock), name(std::move(name)) {
        if (id <= 0 || this->name.empty() || price < 0 || stock < 0)
            throw std::invalid_argument("Неверные данные товара");
    }
    virtual ~Product() = default;
    virtual const char* type() const = 0;
    virtual int shipping() const = 0;
};

class Physical : public Product {
public:
    using Product::Product;
    const char* type() const override { return "physical"; }
    int shipping() const override { return 150; }
};

class Digital : public Product {
public:
    using Product::Product;
    const char* type() const override { return "digital"; }
    int shipping() const override { return 0; }
};

// стратегия выбирает способ учебной оплаты
class Payment {
public:
    virtual ~Payment() = default;
    virtual std::string pay(long long total) const = 0;
};

class Card : public Payment {
public:
    std::string pay(long long) const override { return "карта"; }
};

class Cash : public Payment {
    long long received;
public:
    explicit Cash(long long received) : received(received) {}
    std::string pay(long long total) const override {
        if (received < total) throw std::invalid_argument("Недостаточно наличных");
        return "наличные";
    }
};

struct Order {
    long long total;
    std::string method, items;
};

// магазин владеет каталогом, корзиной и оформленными заказами
class Shop {
    std::vector<std::unique_ptr<Product>> products;
    std::map<int, int> cart;
    std::vector<Order> orders;

    Product& find(int id) const {
        auto item = std::find_if(products.begin(), products.end(),
                                 [id](const auto& product) { return product->id == id; });
        if (item == products.end()) throw std::out_of_range("Товар не найден");
        return **item;
    }

public:
    // создаём товар нужного типа при вводе или чтении файла
    void addProduct(const std::string& type, int id, const std::string& name, int price, int stock) {
        for (const auto& product : products)
            if (product->id == id) throw std::invalid_argument("Этот номер уже занят");
        if (type == "physical") products.push_back(std::make_unique<Physical>(id, name, price, stock));
        else if (type == "digital") products.push_back(std::make_unique<Digital>(id, name, price, stock));
        else throw std::invalid_argument("Неизвестный тип товара");
    }

    // сортируем список ссылок и отбираем товары по части названия
    void catalog(const std::string& query = "", bool byPrice = true) const {
        std::vector<const Product*> matches;
        for (const auto& product : products)
            if (product->name.find(query) != std::string::npos) matches.push_back(product.get());
        std::sort(matches.begin(), matches.end(), [byPrice](const Product* first, const Product* second) {
            if (byPrice && first->price != second->price) return first->price < second->price;
            if (first->name != second->name) return first->name < second->name;
            return first->id < second->id;
        });
        if (matches.empty()) std::cout << "Товары не найдены.\n";
        for (const Product* product : matches)
            std::cout << product->id << ". " << product->name << " — " << product->price
                      << " руб., остаток " << product->stock << ", доставка " << product->shipping() << "\n";
    }

    // меняем количество только после проверки остатков
    void addToCart(int id, int quantity) {
        const auto& product = find(id);
        auto current = cart.find(id);
        int reserved = current == cart.end() ? 0 : current->second;
        if (quantity <= 0 || quantity > product.stock - reserved)
            throw std::invalid_argument("Недопустимое количество товара");
        cart[id] = reserved + quantity;
    }

    void removeFromCart(int id) {
        if (cart.erase(id) == 0) throw std::out_of_range("Товара нет в корзине");
    }

    long long cartTotal() const {
        long long total = 0;
        for (auto [id, quantity] : cart) {
            const auto& product = find(id);
            total += 1LL * product.price * quantity + product.shipping();
        }
        return total;
    }

    void showCart() const {
        for (auto [id, quantity] : cart)
            std::cout << id << ". " << find(id).name << " × " << quantity << '\n';
        std::cout << "Итого с доставкой: " << cartTotal() << " руб.\n";
    }

    // списываем остатки только после подтверждения оплаты
    void checkout(const Payment& payment) {
        if (cart.empty()) throw std::logic_error("Корзина пуста");
        long long total = cartTotal();
        std::string method = payment.pay(total);
        std::ostringstream details;
        for (auto [id, quantity] : cart)
            details << find(id).name << " × " << quantity << "; ";
        orders.push_back({total, method, details.str()});
        for (auto [id, quantity] : cart) find(id).stock -= quantity;
        cart.clear();
        std::cout << "Заказ оформлен. Оплата: " << method << ", " << total << " руб.\n";
    }

    void showOrders() const {
        if (orders.empty()) std::cout << "Заказов пока нет.\n";
        for (std::size_t i = 0; i < orders.size(); ++i)
            std::cout << "Заказ " << i + 1 << ": " << orders[i].total << " руб., "
                      << orders[i].method << " — " << orders[i].items << '\n';
    }

    // сохраняем состояние с кавычками вокруг строк
    void save(const std::string& path) const {
        std::ofstream out(path);
        if (!out) throw std::runtime_error("Не удалось открыть файл для записи");
        out << "SHOP1\n" << products.size() << '\n';
        for (const auto& product : products)
            out << product->type() << ' ' << product->id << ' ' << product->price << ' '
                << product->stock << ' ' << std::quoted(product->name) << '\n';
        out << cart.size() << '\n';
        for (auto [id, quantity] : cart) out << id << ' ' << quantity << '\n';
        out << orders.size() << '\n';
        for (const auto& order : orders)
            out << order.total << ' ' << std::quoted(order.method) << ' ' << std::quoted(order.items) << '\n';
        out.close();
        if (!out) throw std::runtime_error("Ошибка записи файла");
    }

    // проверяем прочитанные данные до замены текущего магазина
    void load(const std::string& path) {
        std::ifstream in(path);
        std::string header;
        if (!(in >> header) || header != "SHOP1") throw std::runtime_error("Неверный файл магазина");
        auto readSize = [&in]() {
            int size;
            if (!(in >> size) || size < 0) throw std::runtime_error("Ошибка чтения числа записей");
            return size;
        };
        Shop restored;
        for (int i = readSize(); i > 0; --i) {
            std::string type, name;
            int id, price, stock;
            if (!(in >> type >> id >> price >> stock >> std::quoted(name)))
                throw std::runtime_error("Ошибка чтения товара");
            restored.addProduct(type, id, name, price, stock);
        }
        for (int i = readSize(); i > 0; --i) {
            int id, quantity;
            if (!(in >> id >> quantity)) throw std::runtime_error("Ошибка чтения корзины");
            restored.addToCart(id, quantity);
        }
        for (int i = readSize(); i > 0; --i) {
            Order order{};
            if (!(in >> order.total >> std::quoted(order.method) >> std::quoted(order.items)) ||
                order.total < 0 || (order.method != "карта" && order.method != "наличные"))
                throw std::runtime_error("Ошибка чтения заказа");
            restored.orders.push_back(order);
        }
        *this = std::move(restored);
    }
};

// читаем строки целиком, чтобы после ошибки меню продолжало работать
std::string readLine(const char* prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) throw std::runtime_error("Ввод завершён");
    return line;
}

int readInt(const char* prompt) {
    std::istringstream input(readLine(prompt));
    int value;
    char extra;
    if (!(input >> value) || (input >> extra)) throw std::invalid_argument("Введите целое число");
    return value;
}

// действия меню используют те же операции, что и демонстрация
void menu(Shop& shop) {
    while (std::cin) {
        try {
            int action = readInt("\n1 Каталог | 2 Поиск | 3 Новый товар | 4 В корзину | 5 Корзина\n"
                                 "6 Убрать | 7 Оплата | 8 Заказы | 9 Сохранить | 10 Загрузить | 0 Выход\n> ");
            if (action == 0) return;
            if (action == 1) shop.catalog("", readInt("1 — по цене, 2 — по названию: ") != 2);
            else if (action == 2) shop.catalog(readLine("Часть названия: "));
            else if (action == 3) {
                auto type = readLine("Тип physical или digital: ");
                auto name = readLine("Название: ");
                int id = readInt("Номер: "), price = readInt("Цена: "), stock = readInt("Остаток: ");
                shop.addProduct(type, id, name, price, stock);
            } else if (action == 4) {
                int id = readInt("Номер товара: ");
                shop.addToCart(id, readInt("Количество: "));
            } else if (action == 5) shop.showCart();
            else if (action == 6) shop.removeFromCart(readInt("Номер товара: "));
            else if (action == 7) {
                int method = readInt("1 — карта, 2 — наличные: ");
                if (method == 1) shop.checkout(Card{});
                else if (method == 2) shop.checkout(Cash(readInt("Сумма: ")));
                else throw std::invalid_argument("Неизвестный способ оплаты");
            } else if (action == 8) shop.showOrders();
            else if (action == 9) shop.save(readLine("Имя файла: "));
            else if (action == 10) shop.load(readLine("Имя файла: "));
            else throw std::invalid_argument("Неизвестная команда");
        } catch (const std::exception& error) {
            if (std::cin.eof()) return;
            std::cout << "Ошибка: " << error.what() << '\n';
        }
    }
}

// в демонстрации оформляем заказ и читаем его из созданного файла
int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    try {
        Shop shop;
        shop.addProduct("physical", 1, "Рюкзак", 1400, 3);
        shop.addProduct("digital", 2, "Электронная книга", 450, 8);
        if (argc > 1 && std::string(argv[1]) == "--menu") {
            menu(shop);
            return 0;
        }
        std::cout << "Лабораторная № 16. Интернет-магазин\n\nКаталог по цене:\n";
        shop.catalog();
        shop.addToCart(1, 1);
        shop.addToCart(2, 2);
        std::cout << "\nКорзина:\n";
        shop.showCart();
        if (shop.cartTotal() != 2450) throw std::logic_error("Неверная сумма корзины");
        try {
            shop.checkout(Cash(100));
            throw std::logic_error("Недостаточная оплата принята");
        } catch (const std::invalid_argument& error) {
            std::cout << "Проверка оплаты: " << error.what() << '\n';
        }
        shop.checkout(Card{});
        shop.save("shop_demo.txt");
        Shop loaded;
        loaded.load("shop_demo.txt");
        std::cout << "\nПосле загрузки:\n";
        loaded.showOrders();
        loaded.catalog();
        std::cout << "Все проверки пройдены.\n";
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
