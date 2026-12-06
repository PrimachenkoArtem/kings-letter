// Абстрактный класс-интерфейс (чисто виртуальные функции).
// Нужен, чтобы Game работал с Героем и Колдуном одинаково: полиморфизм.
#ifndef KINGS_LETTER_IPLAYABLE_ROLE_H
#define KINGS_LETTER_IPLAYABLE_ROLE_H

#include <string>

// Абстрактный интерфейс роли игрока (чисто виртуальные функции).
// Герой и Колдун наследуют этот класс и реализуют свою логику победы/поражения.
class IPlayableRole {
public:
    virtual ~IPlayableRole() {}

    virtual std::string getName() const = 0;
    virtual std::string getGoal() const = 0;

    // Обработка выбранного действия сцены (идентификатор из txt-файла).
    virtual void performAction(const std::string& actionId) = 0;

    virtual bool checkWinCondition() const = 0;
    virtual bool checkLoseCondition() const = 0;

    // Имя файла со сценами внутри game_data/scenes/
    virtual std::string sceneFile() const = 0;

    // Стартовая сцена итерации.
    virtual std::string startSceneId() const = 0;
};

#endif
