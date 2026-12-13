// Мир хранит флаги сюжета (меч, ловушки) и список открытых концовок.
// Файл сохранения: game_data/saves/progress.txt, строки вида ключ=значение.
#ifndef KINGS_LETTER_WORLD_H
#define KINGS_LETTER_WORLD_H

#include <string>
#include <vector>

// Состояние мира: флаги сюжета и прогресс. Сохранение — простой txt key=value.
class World {
public:
    World();

    void resetPlaythrough();
    // Сброс флагов сборов итерации 3 при новой попытке (меч сбрасывается в resetPlaythrough).
    void resetForNewAttempt();

    bool hasSword() const;
    void setHasSword(bool value);

    bool hasCoinPouch() const;
    void setHasCoinPouch(bool value);

    bool hasArmor() const;
    void setHasArmor(bool value);

    bool hasMap() const;
    void setHasMap(bool value);
    bool hasPotion() const;
    void setHasPotion(bool value);
    bool hasKey() const;
    void setHasKey(bool value);

    bool orcsGuarding() const;
    void setOrcsGuarding(bool value);

    bool trapsActivated() const;
    void setTrapsActivated(bool value);

    int strength() const;
    void loseStrength(int amount);
    int battleMistakes() const;
    void recordBattleMistake();

    // Итерация 6 (Колдун): книги в библиотеке и подвале, закрытое окно.
    int libraryBooksRead() const;
    void incrementLibraryBooks();
    bool readBasementBook() const;
    void setReadBasementBook(bool value);
    bool closedWindow() const;
    void setClosedWindow(bool value);

    // Финальное ветвление: true — битва (hero7a), false — разговор (hero7b).
    // Не сбрасывается в resetPlaythrough: выбирается в конце итерации 6,
    // а читается при старте итерации 7.
    bool getBattlePath() const;
    void setBattlePath(bool value);

    // Итог текущей партии: sleep / strangle / no_chance / wizard_win / wizard_lose / wizard_surrender
    std::string currentEnding() const;
    void setCurrentEnding(const std::string& id);

    bool isEndingCompleted(const std::string& id) const;
    void markEndingCompleted(const std::string& id);
    const std::vector<std::string>& completedEndings() const;
    static int nextIterationForEnding(const std::string& id);

    int unlockedIteration() const;
    void unlockIteration(int n);

    bool load();
    bool save() const;

private:
    bool hasSword_;
    bool hasCoinPouch_;
    bool hasArmor_;
    bool hasMap_;
    bool hasPotion_;
    bool hasKey_;
    bool orcsGuarding_;
    bool trapsActivated_;
    int strength_;
    int battleMistakes_;
    int libraryBooksRead_;
    bool readBasementBook_;
    bool closedWindow_;
    bool battlePath_;
    std::string currentEnding_;
    std::vector<std::string> completedEndings_;
    int unlockedIteration_;

    static std::vector<std::string> splitList(const std::string& raw);
    static std::string joinList(const std::vector<std::string>& items);
    void recalculateUnlockedIteration();
};

#endif
