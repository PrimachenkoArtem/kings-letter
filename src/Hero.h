#ifndef KINGS_LETTER_HERO_H
#define KINGS_LETTER_HERO_H

#include "IPlayableRole.h"

class World;

// Играбельная роль «Герой»: итерации 1, 3 (кузница) и 5 (орки и жаба). Наследует IPlayableRole.
class Hero : public IPlayableRole {
public:
    explicit Hero(World& world, int iteration = 1);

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
