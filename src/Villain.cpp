#include "Villain.h"

#include "World.h"

Villain::Villain(World& world, int iteration) : world_(world), iteration_(iteration) {}

std::string Villain::getName() const {
    return "Колдун";
}

std::string Villain::getGoal() const {
    if (iteration_ >= 4) {
        return "Подготовиться к визиту рыцаря и удержать замок";
    }
    return "Удержать золото и остановить героя";
}

void Villain::performAction(const std::string& actionId) {
    if (actionId == "resist") {
        world_.setTrapsActivated(true);
        world_.setOrcsGuarding(true);
        world_.setCurrentEnding("wizard_win");
        world_.markEndingCompleted("wizard_win");
    } else if (actionId == "no_resist") {
        world_.setCurrentEnding("wizard_lose");
        world_.markEndingCompleted("wizard_lose");
    } else if (actionId == "surrender") {
        world_.setCurrentEnding("wizard_surrender");
        world_.markEndingCompleted("wizard_surrender");
    } else if (actionId == "call_orcs") {
        world_.setOrcsGuarding(true);
    }
}

bool Villain::checkWinCondition() const {
    const std::string& e = world_.currentEnding();
    return e == "wizard_win" || e == "orc_bodyguards";
}

bool Villain::checkLoseCondition() const {
    const std::string& e = world_.currentEnding();
    return e == "wizard_lose" || e == "wizard_surrender"
        || e == "paranoia" || e == "too_confident" || e == "unprepared";
}

std::string Villain::sceneFile() const {
    if (iteration_ >= 4) {
        return "scenes/villain4.txt";
    }
    return "scenes/villain.txt";
}

std::string Villain::startSceneId() const {
    if (iteration_ >= 4) {
        return "office2";
    }
    return "study";
}
