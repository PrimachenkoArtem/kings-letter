#include "Hero.h"
#include "World.h"

#include <iostream>

int main() {
    World trappedWorld;
    trappedWorld.setTrapsActivated(true);
    Hero trappedHero(trappedWorld, 3);
    trappedHero.performAction("depart");
    if (trappedWorld.strength() != 2) {
        std::cerr << "An activated trap should cost one strength.\n";
        return 1;
    }

    World orcWorld;
    Hero orcFight(orcWorld, 5);
    orcFight.performAction("fight");
    if (orcWorld.strength() != 1) {
        std::cerr << "The orc fight should cost two strength.\n";
        return 1;
    }

    World battleWorld;
    battleWorld.setHasSword(true);
    battleWorld.setHasArmor(true);
    Hero battleHero(battleWorld, 7);
    battleHero.performAction("atk1");
    battleHero.performAction("parry2");
    battleHero.performAction("atk3");
    if (battleWorld.battleMistakes() != 1 || !battleWorld.currentEnding().empty()) {
        std::cerr << "Armor should forgive one incorrect battle move.\n";
        return 1;
    }
    battleHero.performAction("parry4");
    if (battleWorld.currentEnding() != "ending_defeat") {
        std::cerr << "A second incorrect move should end the battle in defeat.\n";
        return 1;
    }

    World unarmoredWorld;
    unarmoredWorld.setHasSword(true);
    Hero unarmoredHero(unarmoredWorld, 7);
    unarmoredHero.performAction("parry1");
    if (unarmoredWorld.currentEnding() != "ending_defeat") {
        std::cerr << "Without armor, an incorrect move should end the battle.\n";
        return 1;
    }

    return 0;
}
