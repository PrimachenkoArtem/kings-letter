#ifndef KINGS_LETTER_SCENE_H
#define KINGS_LETTER_SCENE_H

#include <map>
#include <string>
#include <vector>

// Действие в сцене: идентификатор, подпись в меню, следующая сцена или концовка.
struct SceneAction {
    std::string id;
    std::string label;
    std::string next;      // id следующей сцены
    std::string ending;    // если непусто — переход к концовке
};

struct Scene {
    std::string id;
    std::string type;      // narration | choice | ending_gate | gate_armor | gate_sword
    std::string title;
    std::string location;
    std::string ascii;     // имя файла в game_data/ascii/
    std::string text;
    std::string fail_ending;
    std::string win_ending;
    std::string ok_next;
    std::string fail_next;
    std::vector<SceneAction> actions;
};

class SceneBook {
public:
    bool loadFromFile(const std::string& path);
    const Scene* find(const std::string& id) const;
    std::string loadAscii(const std::string& name) const;
    std::string loadEnding(const std::string& id) const;

private:
    std::map<std::string, Scene> scenes_;
};

#endif
