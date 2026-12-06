#ifndef KINGS_LETTER_GAME_H
#define KINGS_LETTER_GAME_H

#include "Input.h"
#include "MenuTree.h"
#include "Scene.h"
#include "Window.h"
#include "World.h"

#include <string>

class IPlayableRole;

// Главный класс: цикл меню и прохождение итерации.
class Game {
public:
    Game();
    int run();

private:
    Window window_;
    World world_;
    Input input_;
    SceneBook book_;
    MenuTree menuTree_;

    void drawMainMenu(int selected);
    void playIteration(int iteration);
    void runStory(IPlayableRole& role);
    void showEnding(const std::string& endingId, IPlayableRole* role);
    void paintScene(const Scene& scene, int selectedAction);
    void waitEnter();
};

#endif
