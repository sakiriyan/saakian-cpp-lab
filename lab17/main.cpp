#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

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

class Album : public Music {
    std::string studio;
public:
    Album(const std::string& t, const std::string& a, int y, int s, int r, std::string studio)
        : Music(t, a, y, s, r), studio(std::move(studio)) {}
    const char* type() const override { return "album"; }
    const char* label() const override { return "Альбом"; }
    std::string detail() const override { return "студия: " + studio; }
    const std::string& extra() const override { return studio; }
};

class Artist : public Music {
    std::string country;
public:
    Artist(const std::string& t, const std::string& a, int y, int s, int r, std::string country)
        : Music(t, a, y, s, r), country(std::move(country)) {}
    const char* type() const override { return "artist"; }
    const char* label() const override { return "Исполнитель"; }
    std::string detail() const override { return "страна: " + country; }
    const std::string& extra() const override { return country; }
};

using Catalog = std::vector<std::unique_ptr<Music>>;

// выбираем производный тип по его отметке в файле или меню
std::unique_ptr<Music> makeMusic(const std::string& type, const std::string& title,
                                 const std::string& artist, int year, int seconds,
                                 int rating, const std::string& extra) {
    if (type == "song") return std::make_unique<Song>(title, artist, year, seconds, rating, extra);
    if (type == "album") return std::make_unique<Album>(title, artist, year, seconds, rating, extra);
    if (type == "artist") return std::make_unique<Artist>(title, artist, year, seconds, rating, extra);
    throw std::invalid_argument("Неизвестный тип записи");
}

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

// вызываем виртуальные методы через общий тип записи
void printMusic(const Music& item) {
    std::cout << item.label() << " | " << item.title << " | " << item.artist << " | "
              << item.year << " | " << item.seconds << " с | " << item.rating << "/10 | "
              << item.detail() << '\n';
}

void printFound(const std::vector<const Music*>& found) {
    if (found.empty()) std::cout << "Совпадений нет.\n";
    for (const Music* item : found) printMusic(*item);
}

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

// читаем команды построчно, чтобы ошибки не прерывали меню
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

// даём доступ ко всем критериям поиска и сортировки из меню
void menu(Catalog& catalog) {
    while (std::cin) {
        try {
            int command = readInt("\n1 Список | 2 Добавить | 3 Удалить | 4 Сортировать | 5 Найти\n"
                                  "6 Сохранить | 7 Загрузить | 0 Выход\n> ");
            if (command == 0) return;
            if (command == 1) {
                if (catalog.empty()) std::cout << "Каталог пуст.\n";
                for (std::size_t i = 0; i < catalog.size(); ++i) {
                    std::cout << i + 1 << ". ";
                    printMusic(*catalog[i]);
                }
            } else if (command == 2) {
                const auto type = readLine("Тип song, album или artist: ");
                const auto title = readLine("Название или имя: ");
                const auto artist = readLine("Исполнитель: ");
                int year = readInt("Год: "), seconds = readInt("Длительность в секундах: ");
                int rating = readInt("Рейтинг от 0 до 10: ");
                const auto extra = readLine("Жанр, студия или страна: ");
                catalog.push_back(makeMusic(type, title, artist, year, seconds, rating, extra));
            } else if (command == 3) {
                int id = readInt("Номер записи: ");
                if (id < 1 || static_cast<std::size_t>(id) > catalog.size())
                    throw std::out_of_range("Запись не найдена");
                catalog.erase(catalog.begin() + id - 1);
            } else if (command == 4) {
                int sort = readInt("1 — длительность, 2 — рейтинг: ");
                if (sort < 1 || sort > 2) throw std::invalid_argument("Неизвестный критерий");
                sortMusic(catalog, sort == 1);
            } else if (command == 5) {
                int field = readInt("1 — год, 2 — название, 3 — исполнитель: ");
                if (field == 1) printFound(searchMusic(catalog, Field::Year, "", readInt("Год: ")));
                else if (field == 2) printFound(searchMusic(catalog, Field::Title, readLine("Название: ")));
                else if (field == 3) printFound(searchMusic(catalog, Field::Artist, readLine("Исполнитель: ")));
                else throw std::invalid_argument("Неизвестный критерий");
            } else if (command == 6) save(catalog, readLine("Имя файла: "));
            else if (command == 7) catalog = load(readLine("Имя файла: "));
            else throw std::invalid_argument("Неизвестная команда");
        } catch (const std::exception& error) {
            if (std::cin.eof()) return;
            std::cout << "Ошибка: " << error.what() << '\n';
        }
    }
}

// сравниваем порядок сортировки, результаты поиска и сохранённые записи
int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    try {
        Catalog catalog;
        catalog.push_back(makeMusic("song", "Утро", "Тихий берег", 2024, 185, 8, "инди"));
        catalog.push_back(makeMusic("album", "Огни", "Тихий берег", 2025, 2100, 9, "Маяк"));
        catalog.push_back(makeMusic("artist", "Линия", "Линия", 2024, 3600, 7, "Россия"));
        if (argc > 1 && std::string(argv[1]) == "--menu") {
            menu(catalog);
            return 0;
        }
        std::cout << "Лабораторная № 17. Музыкальный каталог\n\nПо длительности:\n";
        sortMusic(catalog, true);
        if (catalog.front()->seconds != 185) throw std::logic_error("Ошибка сортировки");
        for (const auto& item : catalog) printMusic(*item);
        sortMusic(catalog, false);
        if (catalog.front()->rating != 9) throw std::logic_error("Ошибка сортировки");
        std::cout << "\nПервый по рейтингу: " << catalog.front()->title << "\n";
        const auto byYear = searchMusic(catalog, Field::Year, "", 2024);
        const auto byTitle = searchMusic(catalog, Field::Title, "Утро");
        const auto byArtist = searchMusic(catalog, Field::Artist, "Тихий берег");
        if (byYear.size() != 2 || byTitle.size() != 1 || byArtist.size() != 2)
            throw std::logic_error("Ошибка поиска");
        std::cout << "Поиск по году 2024: " << byYear.size() << "\nПо названию «Утро»: "
                  << byTitle.size() << "\nПо исполнителю «Тихий берег»: " << byArtist.size() << '\n';
        save(catalog, "music_demo.txt");
        Catalog restored = load("music_demo.txt");
        if (restored.size() != 3 || restored.front()->detail() != catalog.front()->detail())
            throw std::logic_error("Ошибка загрузки");
        std::cout << "После сохранения и загрузки: " << restored.size() << " записи.\n";
        try {
            makeMusic("unknown", "Проба", "Проба", 2024, 0, 12, "");
            throw std::logic_error("Неверный тип приняли");
        } catch (const std::invalid_argument& error) {
            std::cout << "Проверка исключения: " << error.what() << '\n';
        }
        std::cout << "Все проверки пройдены.\n";
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
