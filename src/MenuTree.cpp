#include "MenuTree.h"

#include "Colors.h"
#include "Input.h"
#include "Scene.h"
#include "Window.h"
#include "World.h"

MenuTree::MenuTree(World& world) : world_(world), selected_(0) {}

void MenuTree::rebuild() {
    nodes_.clear();

    Node i1;
    i1.isIteration = true;
    i1.iteration = 1;
    i1.title = "Итерация 1: Герой";
    nodes_.push_back(i1);

    const char* heroEndings[][2] = {
        {"sleep", "Сон"},
        {"strangle", "Удушение"},
        {"no_chance", "Без шанса"}
    };
    for (int i = 0; i < 3; ++i) {
        Node n;
        n.isIteration = false;
        n.iteration = 1;
        n.endingId = heroEndings[i][0];
        n.title = heroEndings[i][1];
        nodes_.push_back(n);
    }

    Node i2;
    i2.isIteration = true;
    i2.iteration = 2;
    i2.title = "Итерация 2: Колдун";
    nodes_.push_back(i2);

    const char* wizEndings[][2] = {
        {"wizard_win", "Победа колдуна"},
        {"wizard_lose", "Поражение"},
        {"wizard_surrender", "Сдался"}
    };
    for (int i = 0; i < 3; ++i) {
        Node n;
        n.isIteration = false;
        n.iteration = 2;
        n.endingId = wizEndings[i][0];
        n.title = wizEndings[i][1];
        nodes_.push_back(n);
    }

    Node i3;
    i3.isIteration = true;
    i3.iteration = 3;
    i3.title = "Итерация 3: Кузница";
    nodes_.push_back(i3);

    const char* hero3Endings[][2] = {
        {"burned", "Сожжён"},
        {"honest_fight", "Честный бой"},
        {"slain_melee", "Убит в рукопашной"}
    };
    for (int i = 0; i < 3; ++i) {
        Node n;
        n.isIteration = false;
        n.iteration = 3;
        n.endingId = hero3Endings[i][0];
        n.title = hero3Endings[i][1];
        nodes_.push_back(n);
    }

    if (selected_ < 0 || selected_ >= static_cast<int>(nodes_.size())) {
        selected_ = 0;
    }
}

void MenuTree::draw(Window& window) const {
    window.clear();
    window.setColor(ColorYellow);
    window.drawFrame(1, 1, 78, 24);
    window.printAt(4, 2, "Дерево итераций");
    window.setColor(ColorGray);
    window.printAt(4, 3, "Стрелки / WASD — выбор, Enter — открыть, Esc — назад");

    int row = 5;
    for (std::size_t i = 0; i < nodes_.size(); ++i) {
        const Node& n = nodes_[i];
        const bool isSel = (static_cast<int>(i) == selected_);

        if (n.isIteration) {
            row += 1;
            const bool unlocked = world_.unlockedIteration() >= n.iteration;
            const bool current = unlocked && (n.iteration == world_.unlockedIteration()
                                              || (n.iteration == 1 && world_.unlockedIteration() >= 1));
            // Оранжевый квадрат — доступная итерация; серый — ещё закрыта.
            if (!unlocked) {
                window.setColor(ColorGray);
            } else if (isSel) {
                window.setColor(ColorYellow);
            } else {
                window.setColor(ColorOrange);
            }
            std::string mark = unlocked ? "[■ " : "[× ";
            mark += n.title + "]";
            if (isSel) {
                mark = std::string(" > ") + mark;
            } else {
                mark = std::string("   ") + mark;
            }
            window.printAt(4, row, mark);
            if (current && unlocked) {
                window.setColor(ColorOrange);
            }
        } else {
            const bool done = world_.isEndingCompleted(n.endingId);
            if (done) {
                window.setColor(isSel ? ColorWhite : ColorGray);
            } else {
                window.setColor(isSel ? ColorYellow : ColorGray);
            }
            std::string line = isSel ? " > " : "   ";
            line += "        └─── ";
            line += done ? "[□ " : "[· ";
            line += n.title;
            line += "]";
            window.printAt(4, row, line);
        }
        row += 1;
    }

    window.setColor(ColorBlue);
    std::string traps = world_.trapsActivated()
                            ? "Ловушки замка: АКТИВИРОВАНЫ (для следующей итерации)"
                            : "Ловушки замка: не активированы";
    window.printAt(4, 22, traps);
    window.resetColor();
    window.flush();
}

std::string MenuTree::run(Window& window, Input& input, const SceneBook& book) {
    rebuild();
    for (;;) {
        draw(window);
        Input::Event ev = input.read();
        if (ev.key == Input::KeyEscape) {
            return "back";
        }
        if (ev.key == Input::KeyUp) {
            if (selected_ > 0) {
                --selected_;
            }
        } else if (ev.key == Input::KeyDown) {
            if (selected_ + 1 < static_cast<int>(nodes_.size())) {
                ++selected_;
            }
        } else if (ev.key == Input::KeyEnter) {
            const Node& n = nodes_[static_cast<std::size_t>(selected_)];
            if (n.isIteration) {
                if (world_.unlockedIteration() >= n.iteration) {
                    return std::string("play:") + char('0' + n.iteration);
                }
            } else if (world_.isEndingCompleted(n.endingId)) {
                // Показать текст уже открытой концовки.
                window.clear();
                window.setColor(ColorYellow);
                window.drawFrame(1, 1, 78, 24);
                window.printAt(4, 2, n.title);
                window.setColor(ColorGray);
                const std::string text = book.loadEnding(n.endingId);
                int y = 4;
                std::string line;
                for (std::size_t i = 0; i <= text.size(); ++i) {
                    if (i == text.size() || text[i] == '\n') {
                        if (y < 22) {
                            window.printAt(4, y, line);
                            ++y;
                        }
                        line.clear();
                    } else if (text[i] != '\r') {
                        line.push_back(text[i]);
                    }
                }
                window.setColor(ColorGreen);
                window.printAt(4, 22, "Enter — вернуться к дереву");
                window.flush();
                for (;;) {
                    Input::Event e2 = input.read();
                    if (e2.key == Input::KeyEnter || e2.key == Input::KeyEscape) {
                        break;
                    }
                }
            }
        }
    }
}
