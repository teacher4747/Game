#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <memory>
#include <chrono>
#include <thread>
#include <windows.h>
using namespace std;

// -------------------- Паттерн "Мост" для свойств --------------------
class Property {
public:
    virtual ~Property() = default;
    virtual string getDescription() const = 0;
    virtual bool matches(const Property& other) const = 0;
};

class ShapeProperty : public Property {
    string shape;
public:
    ShapeProperty(const string& s) : shape(s) {}
    string getDescription() const override { return shape; }
    bool matches(const Property& other) const override {
        auto* p = dynamic_cast<const ShapeProperty*>(&other);
        return p && p->shape == shape;
    }
};

class ColorProperty : public Property {
    string color;
public:
    ColorProperty(const string& c) : color(c) {}
    string getDescription() const override { return color; }
    bool matches(const Property& other) const override {
        auto* p = dynamic_cast<const ColorProperty*>(&other);
        return p && p->color == color;
    }
};

// -------------------- Базовые игровые объекты --------------------
class GameObject {
public:
    virtual ~GameObject() = default;
    virtual string getName() const = 0;
    virtual const vector<shared_ptr<Property>>& getProperties() const = 0;
    virtual bool matches(const GameObject& other) const {
        const auto& props = getProperties();
        const auto& otherProps = other.getProperties();
        if (props.size() != otherProps.size()) return false;
        for (size_t i = 0; i < props.size(); ++i)
            if (!props[i]->matches(*otherProps[i]))
                return false;
        return true;
    }
};

class Toy : public GameObject {
    string name;
    vector<shared_ptr<Property>> props;
public:
    Toy(const string& n, const vector<shared_ptr<Property>>& p) : name(n), props(p) {}
    string getName() const override { return name; }
    const vector<shared_ptr<Property>>& getProperties() const override { return props; }
};

class Frame : public GameObject {
    string name;
    vector<shared_ptr<Property>> props;
public:
    Frame(const string& n, const vector<shared_ptr<Property>>& p) : name(n), props(p) {}
    string getName() const override { return name; }
    const vector<shared_ptr<Property>>& getProperties() const override { return props; }
};

// -------------------- Фабричный метод для игрушек --------------------
class ToyFactory {
public:
    static shared_ptr<Toy> createToy(const string& name, const vector<string>& propValues) {
        vector<shared_ptr<Property>> props;
        // Порядок свойств: 0=форма, 1=цвет, 2=материал (если есть)
        for (size_t i = 0; i < propValues.size(); ++i) {
            switch (i) {
            case 0: props.push_back(make_shared<ShapeProperty>(propValues[i])); break;
            case 1: props.push_back(make_shared<ColorProperty>(propValues[i])); break;
            case 2: props.push_back(make_shared<ColorProperty>(propValues[i])); break; // можно расширить
            default: break;
            }
        }
        return make_shared<Toy>(name, props);
    }
};

// -------------------- Игрок и его рука --------------------
class Player {
    vector<shared_ptr<Toy>> toys;
    size_t currentIdx;
public:
    Player(const vector<shared_ptr<Toy>>& t) : toys(t), currentIdx(0) {}

    shared_ptr<Toy> getCurrentToy() const {
        return (currentIdx < toys.size()) ? toys[currentIdx] : nullptr;
    }

    bool hasToys() const { return currentIdx < toys.size(); }

    void removeCurrentToy() {
        if (currentIdx < toys.size())
            toys.erase(toys.begin() + currentIdx);
        // индекс не меняется – следующий элемент становится текущим
    }

    void nextToy() {
        if (currentIdx < toys.size())
            ++currentIdx;
    }

    size_t remainingCount() const { return toys.size() - currentIdx; }
};

// -------------------- Игровая сцена --------------------
class GameScene {
    Player player;
    vector<shared_ptr<Frame>> frames;
    int score;
    chrono::steady_clock::time_point startTime;
    int timeLimitSec;
    int pointsPerMatch;

public:
    GameScene(const Player& p, const vector<shared_ptr<Frame>>& f, int timeLimit, int points)
        : player(p), frames(f), score(0), startTime(chrono::steady_clock::now()),
        timeLimitSec(timeLimit), pointsPerMatch(points) {
    }

    bool isTimeOver() const {
        auto now = chrono::steady_clock::now();
        auto elapsed = chrono::duration_cast<chrono::seconds>(now - startTime).count();
        return elapsed >= timeLimitSec;
    }

    int getRemainingTime() const {
        auto now = chrono::steady_clock::now();
        auto elapsed = chrono::duration_cast<chrono::seconds>(now - startTime).count();
        return max(0, timeLimitSec - (int)elapsed);
    }

    void showStatus() const {
        cout << "\n=== Статус ===\n";
        cout << "Счёт: " << score << " | Осталось времени: " << getRemainingTime() << " сек\n";
        cout << "Осталось игрушек: " << player.remainingCount() << "\n";
        auto toy = player.getCurrentToy();
        if (toy) {
            cout << "Текущая игрушка: " << toy->getName() << " (";
            for (auto& p : toy->getProperties()) cout << p->getDescription() << " ";
            cout << ")\n";
        }
        else {
            cout << "Нет текущей игрушки\n";
        }
        cout << "Доступные отверстия:\n";
        for (size_t i = 0; i < frames.size(); ++i) {
            cout << i + 1 << ". " << frames[i]->getName() << " (";
            for (auto& p : frames[i]->getProperties()) cout << p->getDescription() << " ";
            cout << ")\n";
        }
    }

    void inspectToy() {
        auto toy = player.getCurrentToy();
        if (!toy) {
            cout << "Нет игрушки для осмотра.\n";
            return;
        }
        cout << "Осмотр игрушки:\n";
        cout << "Название: " << toy->getName() << "\nСвойства: ";
        for (auto& p : toy->getProperties()) cout << p->getDescription() << " ";
        cout << "\n";
    }

    void inspectFrame(int idx) {
        if (idx < 1 || idx >(int)frames.size()) {
            cout << "Неверный номер отверстия.\n";
            return;
        }
        auto frame = frames[idx - 1];
        cout << "Осмотр отверстия:\n";
        cout << "Название: " << frame->getName() << "\nСвойства: ";
        for (auto& p : frame->getProperties()) cout << p->getDescription() << " ";
        cout << "\n";
    }

    bool tryPlaceToy(int idx) {
        if (idx < 1 || idx >(int)frames.size()) {
            cout << "Неверный номер отверстия.\n";
            return false;
        }
        auto toy = player.getCurrentToy();
        if (!toy) {
            cout << "Нет игрушки для размещения.\n";
            return false;
        }
        auto frame = frames[idx - 1];
        if (toy->matches(*frame)) {
            cout << "Попадание! Игрушка подошла к отверстию!\n";
            score += pointsPerMatch;
            player.removeCurrentToy();
            return true;
        }
        else {
            cout << "Не подходит. Игрушка не соответствует отверстию.\n";
            player.nextToy();
            return false;
        }
    }

    void nextToy() {
        player.nextToy();
    }

    bool isFinished() const {
        return !player.hasToys() || isTimeOver();
    }

    int getScore() const { return score; }
};

// -------------------- Строитель сцен (разные уровни сложности) --------------------
class SceneBuilder {
public:
    static GameScene buildScene(int difficulty) {
        vector<shared_ptr<Frame>> frames;
        vector<shared_ptr<Toy>> toys;

        switch (difficulty) {
        case 1: // Лёгкий
            frames = {
                make_shared<Frame>("Круглое отверстие", vector<shared_ptr<Property>>{make_shared<ShapeProperty>("круг"), make_shared<ColorProperty>("красный")}),
                make_shared<Frame>("Квадратное отверстие", vector<shared_ptr<Property>>{make_shared<ShapeProperty>("квадрат"), make_shared<ColorProperty>("синий")}),
                make_shared<Frame>("Треугольное отверстие", vector<shared_ptr<Property>>{make_shared<ShapeProperty>("треугольник"), make_shared<ColorProperty>("зелёный")})
            };
            toys = {
                ToyFactory::createToy("Красный круг", {"круг", "красный"}),
                ToyFactory::createToy("Синий квадрат", {"квадрат", "синий"}),
                ToyFactory::createToy("Зелёный треугольник", {"треугольник", "зелёный"})
            };
            return GameScene(Player(toys), frames, 60, 10);

        case 2: // Средний
            frames = {
                make_shared<Frame>("Красный круг", vector<shared_ptr<Property>>{make_shared<ShapeProperty>("круг"), make_shared<ColorProperty>("красный")}),
                make_shared<Frame>("Синий квадрат", vector<shared_ptr<Property>>{make_shared<ShapeProperty>("квадрат"), make_shared<ColorProperty>("синий")}),
                make_shared<Frame>("Зелёный треугольник", vector<shared_ptr<Property>>{make_shared<ShapeProperty>("треугольник"), make_shared<ColorProperty>("зелёный")}),
                make_shared<Frame>("Жёлтый круг", vector<shared_ptr<Property>>{make_shared<ShapeProperty>("круг"), make_shared<ColorProperty>("жёлтый")}),
                make_shared<Frame>("Оранжевый квадрат", vector<shared_ptr<Property>>{make_shared<ShapeProperty>("квадрат"), make_shared<ColorProperty>("оранжевый")})
            };
            toys = {
                ToyFactory::createToy("Красный круг", {"круг", "красный"}),
                ToyFactory::createToy("Синий квадрат", {"квадрат", "синий"}),
                ToyFactory::createToy("Зелёный треугольник", {"треугольник", "зелёный"}),
                ToyFactory::createToy("Жёлтый круг", {"круг", "жёлтый"}),
                ToyFactory::createToy("Оранжевый квадрат", {"квадрат", "оранжевый"})
            };
            return GameScene(Player(toys), frames, 45, 20);

        case 3: // Сложный (три свойства)
            frames = {
                make_shared<Frame>("Красный деревянный круг", vector<shared_ptr<Property>>{make_shared<ShapeProperty>("круг"), make_shared<ColorProperty>("красный"), make_shared<ColorProperty>("дерево")}),
                make_shared<Frame>("Синий металлический квадрат", vector<shared_ptr<Property>>{make_shared<ShapeProperty>("квадрат"), make_shared<ColorProperty>("синий"), make_shared<ColorProperty>("металл")}),
                make_shared<Frame>("Зелёный пластиковый треугольник", vector<shared_ptr<Property>>{make_shared<ShapeProperty>("треугольник"), make_shared<ColorProperty>("зелёный"), make_shared<ColorProperty>("пластик")}),
                make_shared<Frame>("Жёлтый деревянный круг", vector<shared_ptr<Property>>{make_shared<ShapeProperty>("круг"), make_shared<ColorProperty>("жёлтый"), make_shared<ColorProperty>("дерево")}),
                make_shared<Frame>("Оранжевый металлический квадрат", vector<shared_ptr<Property>>{make_shared<ShapeProperty>("квадрат"), make_shared<ColorProperty>("оранжевый"), make_shared<ColorProperty>("металл")}),
                make_shared<Frame>("Фиолетовый пластиковый треугольник", vector<shared_ptr<Property>>{make_shared<ShapeProperty>("треугольник"), make_shared<ColorProperty>("фиолетовый"), make_shared<ColorProperty>("пластик")}),
                make_shared<Frame>("Белый деревянный круг", vector<shared_ptr<Property>>{make_shared<ShapeProperty>("круг"), make_shared<ColorProperty>("белый"), make_shared<ColorProperty>("дерево")})
            };
            toys = {
                ToyFactory::createToy("Красный деревянный круг", {"круг", "красный", "дерево"}),
                ToyFactory::createToy("Синий металлический квадрат", {"квадрат", "синий", "металл"}),
                ToyFactory::createToy("Зелёный пластиковый треугольник", {"треугольник", "зелёный", "пластик"}),
                ToyFactory::createToy("Жёлтый деревянный круг", {"круг", "жёлтый", "дерево"}),
                ToyFactory::createToy("Оранжевый металлический квадрат", {"квадрат", "оранжевый", "металл"}),
                ToyFactory::createToy("Фиолетовый пластиковый треугольник", {"треугольник", "фиолетовый", "пластик"}),
                ToyFactory::createToy("Белый деревянный круг", {"круг", "белый", "дерево"})
            };
            return GameScene(Player(toys), frames, 30, 30);

        default:
            throw runtime_error("Недопустимый уровень сложности");
        }
    }
};

// -------------------- Точка входа --------------------
int main() {
    SetConsoleCP(1251);          
    SetConsoleOutputCP(1251);
    cout << "Добро пожаловать в игру 'Сопоставь предмет'!\n";
    cout << "Выберите уровень сложности:\n";
    cout << "1 - Лёгкий (3 предмета, 60 сек, 10 очков)\n";
    cout << "2 - Средний (5 предметов, 45 сек, 20 очков)\n";
    cout << "3 - Сложный (7 предметов, 30 сек, 30 очков)\n";
    cout << "Ваш выбор: ";
    int choice;
    cin >> choice;

    if (choice < 1 || choice > 3) {
        cout << "Неверный выбор. Завершение игры.\n";
        return 0;
    }

    GameScene scene = SceneBuilder::buildScene(choice);

    while (!scene.isFinished()) {
        scene.showStatus();

        cout << "\nДействия:\n";
        cout << " 1 – осмотреть текущую игрушку\n";
        cout << " 2 – осмотреть отверстие\n";
        cout << " 3 – попробовать поместить игрушку в отверстие\n";
        cout << " 4 – пропустить игрушку (сменить на следующую)\n";
        cout << " 0 – выйти из игры\n";
        cout << "Введите номер действия: ";
        int act;
        cin >> act;

        if (act == 0) break;
        else if (act == 1) scene.inspectToy();
        else if (act == 2) {
            cout << "Введите номер отверстия: ";
            int idx; cin >> idx;
            scene.inspectFrame(idx);
        }
        else if (act == 3) {
            cout << "Введите номер отверстия: ";
            int idx; cin >> idx;
            scene.tryPlaceToy(idx);
        }
        else if (act == 4) {
            scene.nextToy();
        }
        else cout << "Неверное действие!\n";

        this_thread::sleep_for(chrono::milliseconds(500));
    }

    cout << "\n=== ИГРА ОКОНЧЕНА ===\n";
    if (scene.isTimeOver()) cout << "Время вышло!\n";
    else cout << "Вы использовали все игрушки!\n";
    cout << "Ваш итоговый счёт: " << scene.getScore() << "\n";

    return 0;
}