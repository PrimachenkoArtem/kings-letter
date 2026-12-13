#include "Hero.h"

#include "World.h"

Hero::Hero(World& world, int iteration) : world_(world), iteration_(iteration) {}

std::string Hero::getName() const {
    return "Герой";
}

std::string Hero::getGoal() const {
    if (iteration_ >= 7) {
        return world_.getBattlePath() ? "Победить колдуна в решающем бою"
                                      : "Добиться правды и мира с колдуном";
    }
    if (iteration_ >= 5) {
        return "Одолеть колдуна и вернуть золото";
    }
    if (iteration_ >= 3) {
        return "Победить Мордреда и вернуть золото";
    }
    return "Вернуть украденное королевское золото";
}

void Hero::performAction(const std::string& actionId) {
    if (actionId == "depart" && iteration_ == 3 && world_.trapsActivated()) {
        world_.loseStrength(1);
    } else if (actionId == "fight" && iteration_ == 5) {
        world_.loseStrength(2);
    } else if (actionId == "take_sword") {
        world_.setHasSword(true);
    } else if (actionId == "no_sword") {
        world_.setHasSword(false);
    } else if (actionId == "surrender") {
        world_.setCurrentEnding("sleep");
        world_.markEndingCompleted("sleep");
    } else if (actionId == "take_pouch") {
        world_.setHasCoinPouch(true);
    } else if (actionId == "pay_armor") {
        // 50 монет за броню: мешок опустошается, броня надета.
        world_.setHasArmor(true);
        world_.setHasCoinPouch(false);
    } else if (actionId == "atk1" || actionId == "parry1"
               || actionId == "atk2" || actionId == "parry2"
               || actionId == "atk3" || actionId == "parry3"
               || actionId == "atk4" || actionId == "parry4"
               || actionId == "atk5" || actionId == "parry5") {
        const bool correct = actionId == "atk1" || actionId == "parry2"
            || actionId == "parry3" || actionId == "atk4" || actionId == "parry5";
        if (!world_.hasSword() || !correct) {
            world_.recordBattleMistake();
            if (!world_.hasSword()
                || world_.battleMistakes() > (world_.hasArmor() ? 1 : 0)) {
                world_.setCurrentEnding("ending_defeat");
            }
        }
    }
}

bool Hero::checkWinCondition() const {
    const std::string& e = world_.currentEnding();
    return e == "honest_fight" || e == "window_victory"
        || e == "ending_victory" || e == "ending_friendship";
}

bool Hero::checkLoseCondition() const {
    const std::string& e = world_.currentEnding();
    return e == "sleep" || e == "strangle" || e == "no_chance"
        || e == "burned" || e == "slain_melee"
        || e == "exhausted" || e == "frog_defeat"
        || e == "burned5" || e == "slain_melee5"
        || e == "ending_defeat" || e == "ending_dungeon";
}

std::string Hero::sceneFile() const {
    if (iteration_ >= 7) {
        return world_.getBattlePath() ? "scenes/hero7a.txt" : "scenes/hero7b.txt";
    }
    if (iteration_ >= 5) {
        return "scenes/hero5.txt";
    }
    if (iteration_ >= 3) {
        return "scenes/hero3.txt";
    }
    return "scenes/hero.txt";
}

std::string Hero::startSceneId() const {
    if (iteration_ >= 3) {
        return "village";
    }
    return "letter";
}
