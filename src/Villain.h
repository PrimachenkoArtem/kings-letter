#ifndef KINGS_LETTER_VILLAIN_H
#define KINGS_LETTER_VILLAIN_H

#include "IPlayableRole.h"

class World;

// Играбельная роль «Колдун»: итерации 2 и 4. Наследует тот же интерфейс, что и Герой.
class Villain : public IPlayableRole {
public:
    static bool isOrcPhoneNumber(const std::string& number);

    explicit Villain(World& world, int iteration = 2);

    virtual std::string getName() const;
    virtual std::string getGoal() const;
    virtual void performAction(const std::string& actionId);
    virtual bool checkWinCondition() const;
    virtual bool checkLoseCondition() const;
    virtual std::string sceneFile() const;
    virtual std::string startSceneId() const;

private:
    World& world_;
    int iteration_;
};

#endif
