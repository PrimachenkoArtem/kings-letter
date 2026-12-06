// Меню-дерево: итерации ■ связаны с концовками □ полосками └───
// Оранжевый — доступная итерация, серый — пройденная концовка.
#ifndef KINGS_LETTER_MENU_TREE_H
#define KINGS_LETTER_MENU_TREE_H

#include <string>
#include <vector>

class Window;
class World;
class Input;
class SceneBook;

// Дерево итераций и концовок: ASCII-связи, стрелки + Enter.
class MenuTree {
public:
    struct Node {
        bool isIteration;
        int iteration;
        std::string endingId;
        std::string title;
    };

    explicit MenuTree(World& world);

    // Возвращает: "play:1" / "play:2" / "play:3" или "back"
    std::string run(Window& window, Input& input, const SceneBook& book);

private:
    World& world_;
    std::vector<Node> nodes_;
    int selected_;

    void rebuild();
    void draw(Window& window) const;
};

#endif
