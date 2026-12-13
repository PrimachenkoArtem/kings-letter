// Итерация 4: Колдун осматривает замок и может позвонить оркам по телефону.
// Комнаты — подвал, алхимическая, библиотека (заготовки) и кабинет (2 этаж).
#include "CastleExplore.h"

#include "Colors.h"
#include "IPlayableRole.h"
#include "Input.h"
#include "Scene.h"
#include "Window.h"
#include "World.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

namespace {

const char* kRooms[] = {"basement", "alchemy", "library", "office"};
const char* kRoomTitles[] = {"Подвал", "Алхимическая", "Библиотека", "Кабинет (2 этаж)"};

std::string lower(const std::string& s) {
    std::string out = s;
    for (std::size_t i = 0; i < out.size(); ++i) {
        out[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(out[i])));
    }
    return out;
}

std::vector<std::string> splitLines(const std::string& text) {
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

}  // namespace

CastleExplore::CastleExplore(Window& window, Input& input, World& world, SceneBook& book,
                             IPlayableRole& role)
    : window_(window)
    , input_(input)
    , world_(world)
    , book_(book)
    , role_(role)
    , hubSelected_(0)
    , status_("Осмотр замка. Выберите комнату.")
    , finishRequested_(false) {}

bool CastleExplore::getOrcsGuarding() const {
    return world_.orcsGuarding();
}

void CastleExplore::drawMenu() const {
    window_.clear();
    window_.setColor(ColorYellow);
    window_.drawFrame(1, 1, 78, 24);
    window_.printAt(4, 2, menuTitle_);
    for (std::size_t i = 0; i < menuLabels_.size(); ++i) {
        const bool sel = (static_cast<int>(i) == hubSelected_);
        window_.setColor(sel ? ColorOrange : ColorGray);
        window_.printAt(6, 6 + static_cast<int>(i) * 2, std::string(sel ? "■  " : "□  ") + menuLabels_[i]);
    }
    window_.setColor(ColorGray);
    window_.printAt(4, 21, "Стрелки / цифры, Enter — выбрать, Esc — отмена");
    if (!status_.empty()) {
        window_.setColor(ColorWhite);
        const std::vector<std::string> st = splitLines(status_);
        int y = 14;
        for (std::size_t i = 0; i < st.size() && y < 20; ++i, ++y) {
            window_.printAt(4, y, st[i]);
        }
    }
    window_.resetColor();
    window_.flush();
}

void CastleExplore::drawRoom(const std::string& roomId) const {
    window_.clear();
    window_.setColor(ColorYellow);
    window_.drawFrame(1, 1, 78, 24);

    std::string title = roomId;
    const Scene* scene = book_.find(roomId);
    if (scene && !scene->title.empty()) {
        title = scene->title;
    } else {
        for (int i = 0; i < 4; ++i) {
            if (roomId == kRooms[i]) {
                title = kRoomTitles[i];
            }
        }
    }
    window_.printAt(4, 2, title);

    window_.setColor(ColorBlue);
    int y = 4;
    if (scene) {
        const std::string art = book_.loadAscii(scene->ascii);
        const std::vector<std::string> artLines = splitLines(art);
        for (std::size_t i = 0; i < artLines.size() && y < 11; ++i, ++y) {
            window_.printAt(4, y, artLines[i]);
        }
        window_.setColor(ColorWhite);
        y = 12;
        const std::vector<std::string> textLines = splitLines(scene->text);
        for (std::size_t i = 0; i < textLines.size() && y < 17; ++i, ++y) {
            window_.printAt(4, y, textLines[i]);
        }
    }

    window_.setColor(ColorGray);
    window_.printAt(4, 18, "Команда: «осмотреть <объект>», «уйти» — вернуться");
    window_.setColor(ColorWhite);
    int sy = 19;
    const std::vector<std::string> st = splitLines(status_);
    for (std::size_t i = 0; i < st.size() && sy < 22; ++i, ++sy) {
        window_.printAt(4, sy, st[i]);
    }
    window_.setColor(ColorYellow);
    window_.printAt(4, 22, "> ");
    window_.resetColor();
    window_.flush();
}

int CastleExplore::choose(int count) {
    hubSelected_ = 0;
    const int n = count > 0 ? count : 1;
    for (;;) {
        drawMenu();
        Input::Event ev = input_.read();
        if (ev.key == Input::KeyEscape) {
            return -1;
        }
        if (ev.key == Input::KeyUp || ev.key == Input::KeyLeft) {
            hubSelected_ = (hubSelected_ + n - 1) % n;
            continue;
        }
        if (ev.key == Input::KeyDown || ev.key == Input::KeyRight) {
            hubSelected_ = (hubSelected_ + 1) % n;
            continue;
        }
        if (ev.key == Input::KeyChar && ev.ch >= '1' && ev.ch < '1' + n) {
            hubSelected_ = ev.ch - '1';
            ev.key = Input::KeyEnter;
        }
        if (ev.key == Input::KeyEnter) {
            return hubSelected_;
        }
    }
}

bool CastleExplore::visitRoom(const std::string& roomId) {
    status_.clear();
    for (;;) {
        drawRoom(roomId);
        const std::string cmd = lower(input_.readLine());
        if (cmd == "уйти" || cmd == "назад" || cmd == "exit" || cmd.empty()) {
            return false;
        }
        if (!lookCommand(roomId, cmd)) {
            return true;  // «Завершить» — выйти из осмотра совсем.
        }
    }
}

bool CastleExplore::lookCommand(const std::string& roomId, const std::string& cmd) {
    // Ожидаем формат «осмотреть <объект>»; всё остальное — подсказка.
    const std::string prefix = "осмотреть";
    if (cmd.compare(0, prefix.size(), prefix) != 0) {
        status_ = "Не понял. Попробуй: осмотреть <объект>. Например: осмотреть телефон.";
        return true;
    }
    std::string obj = cmd.substr(prefix.size());
    // обрезать пробелы
    std::size_t b = obj.find_first_not_of(" \t");
    obj = (b == std::string::npos) ? "" : obj.substr(b);
    if (obj.empty()) {
        status_ = "Что именно осмотреть? Назови предмет.";
        return true;
    }

    if (roomId == "office") {
        if (obj.find("телефон") != std::string::npos) {
            return phoneMenu();
        }
        if (obj.find("стол") != std::string::npos) {
            status_ = "Стол завален свитками, чертежами и недопитым чаем. Пылились карты замка.";
            world_.setHasMap(true);
        } else if (obj.find("книг") != std::string::npos) {
            status_ = "Книги по боевой магии — все с закладками на страницах про осаду.";
        } else if (obj.find("окн") != std::string::npos) {
            status_ = "Внизу двора — факелы. Кажется, кто-то уже шныряет у ворот.";
        } else {
            status_ = "В кабинете: стол, книги, окно и телефон. Осмотри их по имени.";
        }
        return true;
    }

    // Заготовки: осмотр комнат даёт только атмосферный текст.
    if (roomId == "basement") {
        status_ = "Сырые своды, бочки и пыль. Из темноты доносится капель.";
        if (obj.find("боч") != std::string::npos) {
            world_.setHasKey(true);
        }
    } else if (roomId == "alchemy") {
        status_ = "Котлы, склянки и странные травы. Запах серы.";
        if (obj.find("склян") != std::string::npos) {
            world_.setHasPotion(true);
        }
    } else if (roomId == "library") {
        status_ = "Стеллажи до потолка. Тишина нарушается только шорохом страниц.";
    } else {
        status_ = "Пусто. Здесь ничего примечательного.";
    }
    return true;
}

bool CastleExplore::phoneMenu() {
    menuTitle_ = "Телефон";
    menuLabels_.clear();
    menuLabels_.push_back("Позвонить оркам");
    menuLabels_.push_back("Не звонить");
    const int sel = choose(2);
    if (sel < 0) {
        status_ = "Ты не трогаешь трубку. Телефон молчит.";
        return true;
    }
    if (sel == 1) {
        status_ = "Ты откладываешь телефон. Решение за тобой — пока.";
        return true;
    }

    // Звонок оркам.
    window_.clear();
    window_.setColor(ColorYellow);
    window_.drawFrame(1, 1, 78, 24);
    window_.setColor(ColorWhite);
    window_.printAt(4, 3, "Ты набираешь номер на клочке у телефона. Гудки — и хриплый голос:");
    window_.setColor(ColorOrange);
    window_.printAt(4, 6, "ГРОМ: «Босс, на связи. Замок наш, ворота держим.»");
    window_.setColor(ColorWhite);
    window_.printAt(4, 8, "ГРЫМ (в стороне): «Орки у ворот. Всё чисто.»");
    window_.setColor(ColorGray);
    window_.printAt(4, 10, "Ты вешаешь трубку. Орки уже внутри периметра.");
    window_.resetColor();
    window_.flush();
    input_.read();  // Enter — продолжить

    world_.setOrcsGuarding(true);
    return afterCallMenu();
}

bool CastleExplore::afterCallMenu() {
    menuTitle_ = "Орки вызваны";
    menuLabels_.clear();
    menuLabels_.push_back("Спуститься посмотреть");
    menuLabels_.push_back("Продолжить");
    menuLabels_.push_back("Завершить");
    const int sel = choose(3);
    if (sel < 0 || sel == 1) {
        status_ = "Ты остаёшься в кабинете. Внизу — орки.";
        return true;
    }
    if (sel == 0) {
        window_.clear();
        window_.setColor(ColorYellow);
        window_.drawFrame(1, 1, 78, 24);
        window_.setColor(ColorWhite);
        window_.printAt(4, 4, "Ты спускаешься по винтовой лестнице. У ворот — орки в,");
        window_.printAt(4, 6, "копья воткнуты в землю. Гром вскидывает руку:");
        window_.setColor(ColorOrange);
        window_.printAt(4, 8, "«Босс, мы на месте!»");
        window_.setColor(ColorGray);
        window_.printAt(4, 10, "Ты киваешь и поднимаешься обратно. Охрана расставлена.");
        window_.resetColor();
        window_.flush();
        input_.read();
        status_ = "Орки расставлены. Защита замка готова.";
        return true;
    }
    // Завершить.
    finishRequested_ = true;
    finishAtTable();
    return false;
}

std::string CastleExplore::finishAtTable() {
    window_.clear();
    window_.setColor(ColorYellow);
    window_.drawFrame(1, 1, 78, 24);
    window_.setColor(ColorWhite);
    window_.printAt(4, 4, "Ты возвращаешься за стол. Свитки ждут, чернила сохнут.");
    window_.setColor(ColorGray);
    window_.printAt(4, 7, "Решение принято — теперь остаётся дождаться гостя.");
    window_.resetColor();
    window_.flush();
    input_.read();
    return "back";
}

std::string CastleExplore::run() {
    menuTitle_ = "Осмотр замка — " + role_.getName();
    for (;;) {
        menuLabels_.clear();
        for (int i = 0; i < 4; ++i) {
            menuLabels_.push_back(kRoomTitles[i]);
        }
        menuLabels_.push_back("Закончить осмотр");
        status_ = world_.orcsGuarding()
                      ? "Орки уже вызваны и держат ворота."
                      : "Осмотр замка. Выберите комнату.";
        const int sel = choose(5);
        if (sel < 0) {
            return "back";
        }
        if (sel == 4) {
            finishAtTable();
            return "back";
        }
        if (visitRoom(kRooms[sel]) || finishRequested_) {
            if (!finishRequested_) {
                finishAtTable();
            }
            return "back";
        }
    }
}
