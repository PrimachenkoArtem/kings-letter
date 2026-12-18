#include "World.h"

#include <iostream>

namespace {

bool expectIteration(const World& world, int expected, const char* afterEnding) {
    if (world.unlockedIteration() == expected) {
        return true;
    }
    std::cerr << "Expected iteration " << expected << " after " << afterEnding
              << ", got " << world.unlockedIteration() << '\n';
    return false;
}

}  // namespace

int main() {
    World world;
    if (!expectIteration(world, 1, "new game")) {
        return 1;
    }

    world.markEndingCompleted("sleep");
    if (!expectIteration(world, 1, "sleep")) {
        return 1;
    }
    World strangleWorld;
    strangleWorld.markEndingCompleted("strangle");
    if (!expectIteration(strangleWorld, 2, "strangle")) {
        return 1;
    }
    world.markEndingCompleted("no_chance");
    if (!expectIteration(world, 2, "no_chance")) {
        return 1;
    }

    world.markEndingCompleted("strangle");
    if (!expectIteration(world, 2, "strangle")) {
        return 1;
    }
    world.markEndingCompleted("wizard_lose");
    if (!expectIteration(world, 2, "wizard_lose")) {
        return 1;
    }
    world.markEndingCompleted("wizard_win");
    if (!expectIteration(world, 3, "wizard_win")) {
        return 1;
    }

    world.markEndingCompleted("burned");
    world.markEndingCompleted("slain_melee");
    if (!expectIteration(world, 3, "failed hero endings")) {
        return 1;
    }
    world.markEndingCompleted("honest_fight");
    if (!expectIteration(world, 4, "honest_fight")) {
        return 1;
    }
    world.markEndingCompleted("no_preparation");
    world.markEndingCompleted("paranoia");
    world.markEndingCompleted("too_confident");
    if (!expectIteration(world, 4, "failed villain endings")) {
        return 1;
    }
    world.markEndingCompleted("orc_bodyguards");
    if (!expectIteration(world, 5, "orc_bodyguards")) {
        return 1;
    }
    world.markEndingCompleted("frog_defeat");
    world.markEndingCompleted("exhausted");
    world.markEndingCompleted("burned5");
    world.markEndingCompleted("slain_melee5");
    if (!expectIteration(world, 5, "failed iteration 5 endings")) {
        return 1;
    }
    world.markEndingCompleted("window_victory");
    if (!expectIteration(world, 6, "window_victory")) {
        return 1;
    }

    world.markEndingCompleted("ending_stay");
    if (!expectIteration(world, 7, "ending_stay")) {
        return 1;
    }

    world.markEndingCompleted("ending_battle");
    if (!expectIteration(world, 7, "ending_battle")) {
        return 1;
    }
    if (!world.getBattlePath()) {
        std::cerr << "The battle route was not preserved.\n";
        return 1;
    }

    World stayWorld;
    stayWorld.markEndingCompleted("no_chance");
    stayWorld.markEndingCompleted("strangle");
    stayWorld.markEndingCompleted("wizard_win");
    stayWorld.markEndingCompleted("honest_fight");
    stayWorld.markEndingCompleted("orc_bodyguards");
    stayWorld.markEndingCompleted("window_victory");
    stayWorld.markEndingCompleted("ending_stay");
    if (!expectIteration(stayWorld, 7, "ending_stay")) {
        return 1;
    }
    if (stayWorld.getBattlePath()) {
        std::cerr << "The stay route should select the peaceful variation.\n";
        return 1;
    }

    World repeatedEndingWorld;
    repeatedEndingWorld.markEndingCompleted("no_chance");
    repeatedEndingWorld.markEndingCompleted("wizard_win");
    repeatedEndingWorld.markEndingCompleted("burned");
    repeatedEndingWorld.markEndingCompleted("burned5");
    if (!expectIteration(repeatedEndingWorld, 3, "failed chapters do not open the next one")) {
        return 1;
    }

    World stateWorld;
    stateWorld.setHasSword(true);
    stateWorld.setHasCoinPouch(true);
    stateWorld.setHasArmor(true);
    stateWorld.setOrcsGuarding(true);
    stateWorld.markLibraryBookRead(1);
    stateWorld.setReadBasementBook(true);
    stateWorld.setClosedWindow(true);
    stateWorld.setBattlePath(false);
    stateWorld.loseStrength(2);
    stateWorld.resetPlaythrough();
    if (stateWorld.hasSword() || stateWorld.hasCoinPouch() || stateWorld.hasArmor()
        || stateWorld.strength() != 3 || stateWorld.orcsGuarding()
        || stateWorld.libraryBooksRead() != 0 || stateWorld.readBasementBook()
        || stateWorld.closedWindow() || stateWorld.getBattlePath()) {
        std::cerr << "Playthrough reset did not clear local state and preserve the route.\n";
        return 1;
    }

    World saveWorld;
    saveWorld.markEndingCompleted("no_chance");
    saveWorld.setResumeIteration(2);
    if (!saveWorld.save()) {
        std::cerr << "Could not save the current iteration.\n";
        return 1;
    }
    World loadedWorld;
    if (!loadedWorld.load() || loadedWorld.resumeIteration() != 2
        || loadedWorld.unlockedIteration() != 2) {
        std::cerr << "The current iteration was not restored from the save file.\n";
        return 1;
    }

    return 0;
}
