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
    world.markEndingCompleted("no_chance");
    if (!expectIteration(world, 2, "no_chance")) {
        return 1;
    }

    world.markEndingCompleted("honest_fight");
    if (!expectIteration(world, 2, "out-of-order honest_fight")) {
        return 1;
    }
    world.markEndingCompleted("wizard_lose");
    if (!expectIteration(world, 2, "wizard_lose")) {
        return 1;
    }
    world.markEndingCompleted("wizard_win");
    if (!expectIteration(world, 4, "wizard_win with previously completed honest_fight")) {
        return 1;
    }

    world.markEndingCompleted("burned");
    if (!expectIteration(world, 4, "burned")) {
        return 1;
    }
    world.markEndingCompleted("orc_bodyguards");
    if (!expectIteration(world, 5, "orc_bodyguards")) {
        return 1;
    }
    world.markEndingCompleted("frog_defeat");
    if (!expectIteration(world, 5, "frog_defeat")) {
        return 1;
    }
    world.markEndingCompleted("window_victory");
    if (!expectIteration(world, 6, "window_victory")) {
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

    return 0;
}
