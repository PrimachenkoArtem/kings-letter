#include "Villain.h"

#include "World.h"

Villain::Villain(World& world, int iteration) : world_(world), iteration_(iteration) {}

bool Villain::isOrcPhoneNumber(const std::string& number) {
    return number == "2222" || number == "2223";
}

std::string Villain::getName() const {
    return "Колдун";
}

std::string Villain::getGoal() const {
    if (iteration_ >= 6) {
        return "Подготовить замок и изучить древние книги";
    }
    if (iteration_ >= 4) {
        return "Позвать орков и подготовиться к приходу героя";
    }
    return "Решить, дать герою отпор или поговорить";
}

void Villain::performAction(const std::string& actionId) {
    if (actionId == "resist") {
        world_.setCurrentEnding("wizard_win");
        world_.markEndingCompleted("wizard_win");
    } else if (actionId == "talk") {
        world_.setCurrentEnding("wizard_lose");
        world_.markEndingCompleted("wizard_lose");
    } else if (actionId == "call_orcs") {
        world_.setOrcsGuarding(true);
    } else if (actionId == "book1") {
        world_.markLibraryBookRead(1);
    } else if (actionId == "book2") {
        world_.markLibraryBookRead(2);
    } else if (actionId == "book3") {
        world_.markLibraryBookRead(3);
    } else if (actionId == "read_book") {
        world_.setReadBasementBook(true);
    } else if (actionId == "close") {
        world_.setClosedWindow(true);
    }
}

bool Villain::checkWinCondition() const {
    const std::string& e = world_.currentEnding();
    return e == "wizard_win" || e == "orc_bodyguards" || e == "ending_stay";
}

bool Villain::checkLoseCondition() const {
    const std::string& e = world_.currentEnding();
    return e == "wizard_lose"
        || e == "paranoia" || e == "too_confident" || e == "unprepared"
        || e == "no_preparation" || e == "ending_battle";
}

std::string Villain::sceneFile() const {
    if (iteration_ >= 6) {
        return "scenes/villain6.txt";
    }
    if (iteration_ >= 4) {
        return "scenes/villain4.txt";
    }
    return "scenes/villain.txt";
}

std::string Villain::startSceneId() const {
    if (iteration_ >= 6) {
        return "office3";
    }
    if (iteration_ >= 4) {
        return "office2";
    }
    return "study";
}
