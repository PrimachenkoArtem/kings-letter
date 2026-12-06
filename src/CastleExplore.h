#ifndef KINGS_LETTER_CASTLE_EXPLORE_H
#define KINGS_LETTER_CASTLE_EXPLORE_H

#include <string>

class Window;
class Input;
class World;
class SceneBook;
class IPlayableRole;

// Открытый мир замка (итерация 4): навигация стрелками + осмотр через std::getline.
class CastleExplore {
public:
    CastleExplore(Window& window, Input& input, World& world, SceneBook& book,
                  IPlayableRole& role);

    // "ending:<id>" или "back"
    std::string run();

private:
    Window& window_;
    Input& input_;
    World& world_;
    SceneBook& book_;
    IPlayableRole& role_;
    int hubSelected_;
    std::string status_;

    void drawHub() const;
    bool visitRoom(const std::string& sceneId);
    bool lookCommand(const std::string& roomId, const std::string& cmd);
    bool phoneMenu();
    bool afterCallMenu();
    std::string finishAtTable();
    int choose(int count);
};

#endif
