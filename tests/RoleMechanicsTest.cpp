#include "Hero.h"
#include "Villain.h"
#include "World.h"

#include <iostream>

int main() {
    if (!Villain::isOrcPhoneNumber("2222")
        || !Villain::isOrcPhoneNumber("2223")
        || Villain::isOrcPhoneNumber("1111")) {
        std::cerr << "The phone should only connect to Grom or Grym's numbers.\n";
        return 1;
    }

    World orcWorld;
    Hero orcFight(orcWorld, 5);
    orcFight.performAction("fight");
    if (orcWorld.strength() != 1) {
        std::cerr << "The orc fight should cost two strength.\n";
        return 1;
    }

    World strangleWorld;
    Hero strangleHero(strangleWorld, 1);
    strangleWorld.setCurrentEnding("strangle");
    if (!strangleHero.checkWinCondition() || strangleHero.checkLoseCondition()) {
        std::cerr << "Strangling the wizard should count as a hero victory.\n";
        return 1;
    }

    World swordVictoryWorld;
    Hero swordVictoryHero(swordVictoryWorld, 1);
    swordVictoryWorld.setCurrentEnding("no_chance");
    if (!swordVictoryHero.checkWinCondition() || swordVictoryHero.checkLoseCondition()) {
        std::cerr << "Killing the wizard with the sword should count as a hero victory.\n";
        return 1;
    }

    World booksWorld;
    Villain bookReader(booksWorld, 6);
    bookReader.performAction("book1");
    bookReader.performAction("book1");
    bookReader.performAction("book2");
    if (booksWorld.libraryBooksRead() != 2 || booksWorld.hasReadAllBooks()) {
        std::cerr << "Re-reading one book must not count as reading all three.\n";
        return 1;
    }
    bookReader.performAction("book3");
    if (booksWorld.libraryBooksRead() != 3 || booksWorld.hasReadAllBooks()) {
        std::cerr << "The basement book should still be required.\n";
        return 1;
    }
    bookReader.performAction("read_book");
    if (!booksWorld.hasReadAllBooks()) {
        std::cerr << "All four distinct books should unlock the final meeting.\n";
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
