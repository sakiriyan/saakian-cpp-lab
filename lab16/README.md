# Лабораторная работа № 16

**Дисциплина** — Алгоритмы и структуры данных  
**Институт** — Институт информационных технологий и кибербезопасности  
**Кафедра** — Программная инженерия  
**Тема** — Наследование и полиморфизм. Интернет-магазин  
**Вариант** — № 10  
**Выполнил** — Саакян Аргишти Самвелович  
**Группа** — ПИЖ-б-о-25-2 (2)

## 1. Цель работы

Построить иерархию классов и применить виртуальные методы в консольном магазине.

## 2. Задание

Продвинутый уровень, вариант 10. Реализовать каталог товаров, корзину, оформление заказов и учебную оплату. Добавить сортировку, поиск, меню и сохранение состояния в текстовый файл.

## 3. Краткая теория

Абстрактный класс `Product` задаёт общий интерфейс. Материальные и цифровые товары по-разному рассчитывают доставку. Стратегия `Payment` позволяет выбрать сценарий оплаты через общий интерфейс. Данные банковских карт программа не собирает.

**Диаграмма классов UML**

```mermaid
classDiagram
    class Product {
        <<abstract>>
        +type()
        +shipping()
    }
    class Payment {
        <<abstract>>
        +pay(total)
    }
    class Shop {
        +catalog()
        +addToCart()
        +checkout()
        +save()
        +load()
    }
    Product <|-- Physical
    Product <|-- Digital
    Payment <|-- Card
    Payment <|-- Cash
    Shop *-- Product
    Shop *-- Order
    Shop ..> Payment
```


## 4. Ход работы

Исходный код расположен в [main.cpp](main.cpp).

У товаров общие поля, а тип и доставка определяются производным классом. `unique_ptr<Product>` владеет объектом и удаляет его через виртуальный деструктор.

```cpp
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
```

Оплата оформлена как стратегия. Наличные проверяют достаточность суммы, а учебный сценарий с картой возвращает название выбранного способа.

```cpp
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
```

Корзина хранит количество по номеру товара. После успешной учебной оплаты создаём заказ, уменьшаем остатки и очищаем корзину.

```cpp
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
```

В файл записываем отметки типов и поля каталога, корзины и заказов. При чтении собираем временный магазин и заменяем текущее состояние после проверки записей.

```cpp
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
```

## 5. Сборка и результаты

```powershell
g++ -std=c++17 -finput-charset=UTF-8 -fexec-charset=UTF-8 main.cpp -o lab16.exe
.\lab16.exe
.\lab16.exe --menu
```

Первая команда запуска показывает контрольный пример. Параметр `--menu` включает ручной ввод.

В примере сортируем каталог по цене, кладём в корзину рюкзак и две электронные книги. Итог с доставкой — 2450 рублей. Недостаточная сумма наличных вызывает исключение, после учебной оплаты картой заказ сохраняется и загружается. Для P товаров поиск по номеру или названию занимает O(P) сравнений, сортировка каталога — O(P log P) сравнений после отбора.

![Вывод программы](screenshots/console.jpg)

**Рисунок 1 - Результат выполнения программы.**

## 6. Ответы на контрольные вопросы

1. Наследование позволяет производному классу расширять базовый. В C++ бывает одиночное и множественное, а доступ может быть public, protected или private.
2. Public-наследование выражает отношение «является». Такой производный объект можно использовать через базовый тип.
3. Виртуальный метод выбирается во время работы по фактическому типу объекта.
4. Чисто виртуальный метод объявляют через = 0. Класс с таким методом абстрактный, объект самого класса создать нельзя.
5. Виртуальный деструктор обеспечивает корректное разрушение производного объекта через базовый указатель.
6. Позднее связывание выбирает реализацию виртуального метода во время выполнения.
7. В производном классе объявляем метод с той же сигнатурой. override просит компилятор проверить переопределение.
8. RTTI предоставляет информацию о типе во время выполнения. dynamic_cast проверяет преобразование внутри полиморфной иерархии.
9. К реализации можно обратиться явно через имя базового класса, например Base::method().
10. Диаграмма UML показывает классы, их поля, методы и связи вроде наследования и владения.
11. Стратегия выносит варианты алгоритма за единый интерфейс. В магазине это способы учебной оплаты.
12. Виртуальный деструктор нужен при удалении по базовому указателю, в том числе через unique_ptr базового типа.

## 7. Вывод

Интернет-магазин демонстрирует полиморфную доставку, стратегию оплаты и восстановление состояния из файла.

[Репозиторий GitHub](https://github.com/sakiriyan/saakian-cpp-lab/tree/main/lab16)
