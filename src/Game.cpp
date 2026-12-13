// Игровой цикл: главное меню, загрузка сцен из txt, ветвление, концовки.
// Отрисовка только через Window (ANSI). Ввод — Input (без windows.h / conio.h).
#include "Game.h"

#include "CastleExplore.h"
#include "Colors.h"
#include "Hero.h"
#include "IPlayableRole.h"
#include "PathUtil.h"
#include "Villain.h"

#include <sstream>
#include <vector>

static std::vector<std::string> splitLines(const std::string& text) {
    std::vector<std::string> lines;
    std::string cur;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\n') {
            lines.push_back(cur);
            cur.clear();
        } else if (text[i] != '\r') {
            cur.push_back(text[i]);
        }
    }
    lines.push_back(cur);
    return lines;
}

Game::Game() : menuTree_(world_) {
    world_.load();
}

int Game::run() {
    int selected = 0;
    const int itemCount = 3;
    for (;;) {
        drawMainMenu(selected);
        Input::Event ev = input_.read();
        if (ev.key == Input::KeyUp) {
            selected = (selected + itemCount - 1) % itemCount;
        } else if (ev.key == Input::KeyDown) {
            selected = (selected + 1) % itemCount;
        } else if (ev.key == Input::KeyChar && ev.ch >= '1' && ev.ch <= '3') {
            selected = ev.ch - '1';
            ev.key = Input::KeyEnter;
        }
        if (ev.key == Input::KeyEscape) {
            return 0;
        }
        if (ev.key != Input::KeyEnter) {
            continue;
        }
        if (selected == 0) {
            playIteration(1);
        } else if (selected == 1) {
            const std::string cmd = menuTree_.run(window_, input_, book_);
            if (cmd.find("play:") == 0) {
                playIteration(cmd[5] - '0');
            }
        } else {
            world_.save();
            window_.clear();
            window_.resetColor();
            return 0;
        }
    }
}

void Game::drawMainMenu(int selected) {
    window_.clear();
    window_.setColor(ColorYellow);
    window_.drawFrame(2, 2, 76, 20);
    window_.printAt(22, 4, "П И С Ь М О   К О Р О Л Я");
    window_.setColor(ColorGray);
    window_.printAt(18, 5, "текстовое приключение · курсовая работа");

    const char* items[] = {"Играть", "Дерево итераций", "Выход"};
    for (int i = 0; i < 3; ++i) {
        if (i == selected) {
            window_.setColor(ColorOrange);
            window_.printAt(28, 9 + i * 2, std::string("■  ") + items[i]);
        } else {
            window_.setColor(ColorWhite);
            window_.printAt(28, 9 + i * 2, std::string("□  ") + items[i]);
        }
    }
    window_.setColor(ColorBlue);
    window_.printAt(10, 17, "Стрелки / WASD, Enter. Цифры 1-3 тоже работают.");
    window_.setColor(ColorGray);
    std::ostringstream st;
    st << "Открыто итераций: " << world_.unlockedIteration()
       << "  |  Концовок: " << world_.completedEndings().size();
    window_.printAt(10, 19, st.str());
    window_.resetColor();
    window_.flush();
}

void Game::playIteration(int iteration) {
    // Броня из итерации 3 нужна герою в итерации 5, а в hero5.txt её не получить —
    // сохраняем её через сбросы итераций 4 и 5. Для итераций 1-3 сброс прежний.
    const bool keepArmor = (iteration >= 4) && world_.hasArmor();
    world_.resetPlaythrough();
    if (keepArmor) {
        world_.setHasArmor(true);
    }
    if (iteration <= 1) {
        Hero hero(world_, 1);
        runStory(hero);
    } else if (iteration == 2) {
        Villain villain(world_);
        runStory(villain);
    } else if (iteration == 3) {
        Hero hero(world_, 3);
        runStory(hero);
    } else if (iteration == 4) {
        Villain villain(world_, 4);
        runStory(villain);
    } else if (iteration == 5) {
        Hero hero(world_, 5);
        runStory(hero);
    } else if (iteration == 6) {
        Villain villain(world_, 6);
        runStory(villain);
    } else {
        Hero hero(world_, 7);
        runStory(hero);
    }
    world_.save();
}

void Game::runStory(IPlayableRole& role) {
    if (!book_.loadFromFile(gameDataFile(role.sceneFile()))) {
        window_.clear();
        window_.setColor(ColorRed);
        window_.printAt(2, 2, "Не удалось загрузить сцены: " + role.sceneFile());
        window_.flush();
        waitEnter();
        return;
    }

    std::string sceneId = role.startSceneId();
    while (!sceneId.empty()) {
        const Scene* scene = book_.find(sceneId);
        if (!scene) {
            break;
        }

        // Скрытые развилки: не рисуем, сразу выбираем ветку по флагам мира.
        if (scene->type == "ending_gate") {
            const std::string ending = world_.hasSword() ? "no_chance" : "strangle";
            world_.setCurrentEnding(ending);
            world_.markEndingCompleted(ending);
            showEnding(ending, &role);
            return;
        }
        if (scene->type == "branch_pouch") {
            sceneId = world_.hasCoinPouch() ? scene->ok_next : scene->fail_next;
            continue;
        }
        if (scene->type == "gate_armor") {
            if (!world_.hasArmor()) {
                world_.setCurrentEnding(scene->fail_ending);
                world_.markEndingCompleted(scene->fail_ending);
                showEnding(scene->fail_ending, &role);
                return;
            }
            sceneId = scene->ok_next;
            continue;
        }
        if (scene->type == "gate_sword") {
            const std::string ending = world_.hasSword() ? scene->win_ending : scene->fail_ending;
            world_.setCurrentEnding(ending);
            world_.markEndingCompleted(ending);
            showEnding(ending, &role);
            return;
        }
        if (scene->type == "gate_orcs") {
            const std::string ending = world_.orcsGuarding() ? scene->win_ending : scene->fail_ending;
            world_.setCurrentEnding(ending);
            world_.markEndingCompleted(ending);
            showEnding(ending, &role);
            return;
        }
        if (scene->type == "gate_books") {
            sceneId = (world_.libraryBooksRead() >= 3) ? scene->ok_next : scene->fail_next;
            continue;
        }
        if (scene->type == "gate_all_books") {
            sceneId = world_.hasReadAllBooks() ? scene->ok_next : scene->fail_next;
            continue;
        }
        if (scene->type == "gate_equipment") {
            // Развилка по снаряжению: меч И броня -> ok_next, иначе -> fail_ending.
            if (world_.hasSword() && world_.hasArmor()) {
                sceneId = scene->ok_next;
                continue;
            }
            world_.setCurrentEnding(scene->fail_ending);
            world_.markEndingCompleted(scene->fail_ending);
            showEnding(scene->fail_ending, &role);
            return;
        }

        int selected = 0;
        const int n = static_cast<int>(scene->actions.size());
        for (;;) {
            paintScene(*scene, selected);
            Input::Event ev = input_.read();
            if (n > 0) {
                if (ev.key == Input::KeyUp || ev.key == Input::KeyLeft) {
                    selected = (selected + n - 1) % n;
                    continue;
                }
                if (ev.key == Input::KeyDown || ev.key == Input::KeyRight) {
                    selected = (selected + 1) % n;
                    continue;
                }
                if (ev.key == Input::KeyChar && ev.ch >= '1' && ev.ch < '1' + n) {
                    selected = ev.ch - '1';
                    ev.key = Input::KeyEnter;
                }
            }
            if (ev.key == Input::KeyEscape) {
                return;
            }
            if (ev.key == Input::KeyEnter) {
                break;
            }
        }

        if (n == 0) {
            break;
        }

        const SceneAction& act = scene->actions[static_cast<std::size_t>(selected)];

        if (act.id == "dial_number") {
            window_.setColor(ColorYellow);
            window_.printAt(4, 22, "> Введи номер: ");
            window_.flush();
            const std::string number = input_.readLine();
            sceneId = Villain::isOrcPhoneNumber(number)
                ? "orc_call_1" : "phone_no_answer";
            continue;
        }

        // Особое действие итерации 4: осмотр замка с возможным звонком оркам.
        if (act.id == "explore_castle") {
            CastleExplore explore(window_, input_, world_, book_, role);
            explore.run();
            sceneId = act.next;
            continue;
        }

        role.performAction(act.id);

        if (!act.ending.empty()) {
            world_.setCurrentEnding(act.ending);
            world_.markEndingCompleted(act.ending);
            showEnding(act.ending, &role);
            return;
        }
        if (role.checkWinCondition() || role.checkLoseCondition()) {
            showEnding(world_.currentEnding(), &role);
            return;
        }
        sceneId = act.next;
    }
}

void Game::showEnding(const std::string& endingId, IPlayableRole* role) {
    window_.clear();
    window_.setColor(ColorYellow);
    window_.drawFrame(1, 1, 78, 24);

    const bool win = role && role->checkWinCondition();
    window_.setColor(win ? ColorGreen : ColorRed);
    window_.printAt(4, 2, win ? "КОНЦОВКА · успех" : "КОНЦОВКА");
    if (role) {
        window_.setColor(ColorGray);
        window_.printAt(4, 3, role->getName() + " — " + role->getGoal());
    }

    window_.setColor(ColorWhite);
    const std::string text = book_.loadEnding(endingId);
    const std::vector<std::string> lines = splitLines(text);
    int y = 5;
    for (std::size_t i = 0; i < lines.size() && y < 21; ++i, ++y) {
        window_.printAt(4, y, lines[i]);
    }
    window_.setColor(ColorGreen);
    window_.printAt(4, 22, "Прогресс сохранён. Enter — в меню.");
    window_.resetColor();
    window_.flush();
    waitEnter();
}

void Game::paintScene(const Scene& scene, int selectedAction) {
    window_.clear();
    window_.setColor(ColorYellow);
    window_.drawFrame(1, 1, 78, 24);
    window_.printAt(3, 2, scene.title.empty() ? scene.id : scene.title);

    window_.setColor(ColorBlue);
    const std::string art = book_.loadAscii(scene.ascii);
    int y = 3;
    if (!art.empty()) {
        const std::vector<std::string> artLines = splitLines(art);
        for (std::size_t i = 0; i < artLines.size() && y < 11; ++i, ++y) {
            window_.printAt(4, y, artLines[i]);
        }
    }

    window_.setColor(ColorWhite);
    std::vector<std::string> textLines = splitLines(scene.text);
    if (scene.id == "library" && scene.type == "choice") {
        std::ostringstream progress;
        progress << "Изучено книг: " << world_.libraryBooksRead() << " из 3.";
        textLines.push_back(progress.str());
    }
    y = 12;
    for (std::size_t i = 0; i < textLines.size() && y < 18; ++i, ++y) {
        window_.printAt(4, y, textLines[i]);
    }

    window_.setColor(ColorGray);
    std::string inv = "При себе:";
    inv += world_.hasSword() ? " меч" : " —";
    if (world_.hasCoinPouch()) {
        inv += " · мешок (50)";
    }
    if (world_.hasArmor()) {
        inv += " · броня";
    }
    window_.printAt(4, 18, inv);

    window_.setColor(ColorYellow);
    y = 19;
    for (std::size_t i = 0; i < scene.actions.size(); ++i) {
        const bool sel = (static_cast<int>(i) == selectedAction);
        window_.setColor(sel ? ColorOrange : ColorGray);
        std::string prefix = sel ? " ■ " : " □ ";
        window_.printAt(4, y, prefix + scene.actions[i].label);
        ++y;
        if (y > 22) {
            break;
        }
    }
    window_.resetColor();
    window_.flush();
}

void Game::waitEnter() {
    for (;;) {
        Input::Event ev = input_.read();
        if (ev.key == Input::KeyEnter || ev.key == Input::KeyEscape) {
            return;
        }
    }
}
