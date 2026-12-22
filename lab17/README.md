# Лабораторная работа № 17

**Дисциплина** — Алгоритмы и структуры данных  
**Институт** — Институт информационных технологий и кибербезопасности  
**Кафедра** — Программная инженерия  
**Тема** — Мини-проект. Музыкальный каталог  
**Вариант** — № 10  
**Выполнил** — Саакян Аргишти Самвелович  
**Группа** — ПИЖ-б-о-25-2 (2)

## 1. Цель работы

Применить полиморфизм, контейнеры STL, сериализацию и обработку исключений в консольном мини-проекте.

## 2. Задание

Продвинутый уровень, вариант 10. Реализовать каталог песен, альбомов и исполнителей. Сортировать по длительности и рейтингу, искать по году, названию и исполнителю. Поддержать текстовый файл и меню. В задании № 17 для варианта 10 указана музыка, поэтому мини-проект использует ту же схему наследования и хранения, что № 16, на другой предметной области.

## 3. Краткая теория

Контейнер `vector<unique_ptr<Music>>` хранит объекты разных типов. В файле каждой записи предшествует отметка производного класса. Исключения сообщают о неверном вводе и сбоях файла. Меню перехватывает ошибку и позволяет продолжить работу.

**Диаграмма классов UML**

```mermaid
classDiagram
    class Music {
        <<abstract>>
        +title
        +artist
        +year
        +seconds
        +rating
        +type()
        +detail()
    }
    class Catalog
    Music <|-- Song
    Music <|-- Album
    Music <|-- Artist
    Catalog *-- Music
```

На схеме `Catalog` обозначает псевдоним контейнера, в котором хранятся записи.


## 4. Ход работы

Исходный код расположен в [main.cpp](main.cpp).

Абстрактный класс задаёт поля и интерфейс. Производные классы определяют надпись типа и дополнительное свойство. У песни это жанр, у альбома студия, у исполнителя страна.

```cpp
// общий тип для песни, альбома и исполнителя
class Music {
public:
    std::string title, artist;
    int year, seconds, rating;

    Music(std::string title, std::string artist, int year, int seconds, int rating)
        : title(std::move(title)), artist(std::move(artist)), year(year), seconds(seconds), rating(rating) {
        if (this->title.empty() || this->artist.empty() || year < 1 ||
            seconds < 0 || rating < 0 || rating > 10)
            throw std::invalid_argument("Неверные данные записи");
    }
    virtual ~Music() = default;
    virtual const char* type() const = 0;
    virtual const char* label() const = 0;
    virtual std::string detail() const = 0;
    virtual const std::string& extra() const = 0;
};

class Song : public Music {
    std::string genre;
public:
    Song(const std::string& t, const std::string& a, int y, int s, int r, std::string genre)
        : Music(t, a, y, s, r), genre(std::move(genre)) {}
    const char* type() const override { return "song"; }
    const char* label() const override { return "Песня"; }
    std::string detail() const override { return "жанр: " + genre; }
    const std::string& extra() const override { return genre; }
};
```

Компаратор выбирается по команде меню. Поиск проходит по записям один раз, проверяя год, название или исполнителя.

```cpp
// сортируем по длительности или по рейтингу с развязкой по названию
void sortMusic(Catalog& catalog, bool byDuration) {
    std::stable_sort(catalog.begin(), catalog.end(), [byDuration](const auto& a, const auto& b) {
        if (byDuration && a->seconds != b->seconds) return a->seconds < b->seconds;
        if (!byDuration && a->rating != b->rating) return a->rating > b->rating;
        return a->title < b->title;
    });
}

// выбираем записи по году, части названия или исполнителю
enum class Field { Year, Title, Artist };

std::vector<const Music*> searchMusic(const Catalog& catalog, Field field,
                                      const std::string& query, int year = 0) {
    std::vector<const Music*> found;
    for (const auto& item : catalog) {
        bool matches = field == Field::Year ? item->year == year
                     : field == Field::Title ? item->title.find(query) != std::string::npos
                                             : item->artist.find(query) != std::string::npos;
        if (matches) found.push_back(item.get());
    }
    return found;
}
```

При сохранении записываем заголовок, число записей и их поля. При загрузке фабрика по отметке типа создаёт правильный объект. Текущий каталог заменяется после успешного чтения файла.

```cpp
// сериализуем тип записи вместе с полями и строками в кавычках
void save(const Catalog& catalog, const std::string& path) {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("Не удалось открыть файл для записи");
    out << "MUSIC1\n" << catalog.size() << '\n';
    for (const auto& item : catalog)
        out << item->type() << ' ' << std::quoted(item->title) << ' ' << std::quoted(item->artist)
            << ' ' << item->year << ' ' << item->seconds << ' ' << item->rating
            << ' ' << std::quoted(item->extra()) << '\n';
    out.close();
    if (!out) throw std::runtime_error("Ошибка записи каталога");
}

// собираем новый каталог, прежде чем заменять старый
Catalog load(const std::string& path) {
    std::ifstream in(path);
    std::string header;
    int count;
    if (!(in >> header >> count) || header != "MUSIC1" || count < 0)
        throw std::runtime_error("Не удалось прочитать заголовок каталога");
    Catalog loaded;
    for (int i = 0; i < count; ++i) {
        std::string type, title, artist, extra;
        int year, seconds, rating;
        if (!(in >> type >> std::quoted(title) >> std::quoted(artist)
                 >> year >> seconds >> rating >> std::quoted(extra)))
            throw std::runtime_error("Неполная запись в файле");
        loaded.push_back(makeMusic(type, title, artist, year, seconds, rating, extra));
    }
    return loaded;
}
```

## 5. Сборка и результаты

```powershell
g++ -std=c++17 -finput-charset=UTF-8 -fexec-charset=UTF-8 main.cpp -o lab17.exe
.\lab17.exe
.\lab17.exe --menu
```

Первая команда запуска показывает контрольный пример. Параметр `--menu` включает ручной ввод.

В примере три записи. По длительности первой идёт песня «Утро», по рейтингу лидирует альбом «Огни». По 2024 году найдено две записи, по названию «Утро» одна, по исполнителю «Тихий берег» две. После загрузки снова доступны три записи. Сортировка обычно занимает O(N log N) сравнений, поиск требует O(N) проверок полей.

![Вывод программы](screenshots/console.jpg)

**Рисунок 1 - Результат выполнения программы.**

## 6. Ответы на контрольные вопросы

1. Сериализация переводит состояние объектов в формат, который можно сохранить и восстановить позже.
2. Можно использовать текстовые потоки, JSON, бинарный формат или библиотеки сериализации.
3. Текстовый файл легко читать и проверять, но обычно он занимает больше места.
4. Двоичный формат обычно компактнее, но для переносимости нужно определить представление данных и версию формата.
5. Исключение сообщает об ошибке и передаёт управление обработчику.
6. В try помещают операцию, в throw создают исключение, catch обрабатывает его.
7. catch по std::exception ловит стандартную иерархию и даёт what(). catch (...) принимает любой тип исключения.
8. Есть invalid_argument, out_of_range, logic_error, runtime_error и bad_alloc.
9. Можно унаследоваться от std::runtime_error и передать понятное сообщение в его конструктор.
10. Если исключение выходит из деструктора при обработке другой ошибки, программа может завершиться через std::terminate.
11. Проверяем числовые поля и команды, выбрасываем invalid_argument с сообщением и обрабатываем его в меню.
12. Проверяем открытие, чтение и запись потока. При сбое выбрасываем runtime_error.
13. RAII связывает ресурс со временем жизни объекта. Потоки и unique_ptr освобождают ресурсы при выходе из области видимости.
14. bad_alloc можно перехватить на границе операции, сообщить о нехватке памяти и прекратить операцию.
15. invalid_argument применяется для ввода и неизвестного типа, out_of_range — для номера записи, runtime_error — для файлов.

## 7. Вывод

Каталог хранит три полиморфных типа записей, сортирует и находит их по разным критериям и восстанавливает данные из текстового файла.

[Репозиторий GitHub](https://github.com/sakiriyan/saakian-cpp-lab/tree/main/lab17)
