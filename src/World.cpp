#include "World.h"

#include "PathUtil.h"

#include <fstream>
#include <sstream>

World::World()
    : hasSword_(false)
    , hasCoinPouch_(false)
    , hasArmor_(false)
    , orcsGuarding_(false)
    , trapsActivated_(false)
    , libraryBooksRead_(0)
    , readBasementBook_(false)
    , closedWindow_(false)
    , battlePath_(true)
    , currentEnding_()
    , completedEndings_()
    , unlockedIteration_(1) {}

void World::resetForNewAttempt() {
    hasCoinPouch_ = false;
    hasArmor_ = false;
    orcsGuarding_ = false;
}

void World::resetPlaythrough() {
    hasSword_ = false;
    currentEnding_.clear();
    libraryBooksRead_ = 0;
    readBasementBook_ = false;
    closedWindow_ = false;
    resetForNewAttempt();
}

bool World::hasSword() const {
    return hasSword_;
}

void World::setHasSword(bool value) {
    hasSword_ = value;
}

bool World::hasCoinPouch() const {
    return hasCoinPouch_;
}

void World::setHasCoinPouch(bool value) {
    hasCoinPouch_ = value;
}

bool World::hasArmor() const {
    return hasArmor_;
}

void World::setHasArmor(bool value) {
    hasArmor_ = value;
}

bool World::orcsGuarding() const {
    return orcsGuarding_;
}

void World::setOrcsGuarding(bool value) {
    orcsGuarding_ = value;
}

bool World::trapsActivated() const {
    return trapsActivated_;
}

void World::setTrapsActivated(bool value) {
    trapsActivated_ = value;
}

int World::libraryBooksRead() const {
    return libraryBooksRead_;
}

void World::incrementLibraryBooks() {
    if (libraryBooksRead_ < 3) {
        ++libraryBooksRead_;
    }
}

bool World::readBasementBook() const {
    return readBasementBook_;
}

void World::setReadBasementBook(bool value) {
    readBasementBook_ = value;
}

bool World::closedWindow() const {
    return closedWindow_;
}

void World::setClosedWindow(bool value) {
    closedWindow_ = value;
}

bool World::getBattlePath() const {
    return battlePath_;
}

void World::setBattlePath(bool value) {
    battlePath_ = value;
}

std::string World::currentEnding() const {
    return currentEnding_;
}

void World::setCurrentEnding(const std::string& id) {
    currentEnding_ = id;
}

bool World::isEndingCompleted(const std::string& id) const {
    for (std::size_t i = 0; i < completedEndings_.size(); ++i) {
        if (completedEndings_[i] == id) {
            return true;
        }
    }
    return false;
}

void World::markEndingCompleted(const std::string& id) {
    if (!isEndingCompleted(id)) {
        completedEndings_.push_back(id);
    }
    // После любой концовки героя открываем итерацию колдуна.
    if (id == "sleep" || id == "strangle" || id == "no_chance") {
        unlockIteration(2);
    }
    if (id == "wizard_win" || id == "wizard_lose" || id == "wizard_surrender") {
        unlockIteration(3);
    }
    // Концовки итерации 3 (герой у кузницы) открывают итерацию 4 — Колдуна с телефоном.
    if (id == "burned" || id == "honest_fight" || id == "slain_melee") {
        unlockIteration(4);
    }
    // Любая концовка итерации 4 открывает итерацию 5 — Героя против орков.
    if (id == "orc_bodyguards" || id == "no_preparation"
        || id == "paranoia" || id == "too_confident") {
        unlockIteration(5);
    }
    // Концовки итерации 5 открывают итерацию 6 — финальный выбор Колдуна.
    if (id == "window_victory" || id == "exhausted" || id == "frog_defeat"
        || id == "burned" || id == "slain_melee") {
        unlockIteration(6);
    }
    // Концовки итерации 6 открывают итерацию 7 и выбирают её ветку.
    if (id == "ending_stay") {
        battlePath_ = false;
        unlockIteration(7);
    }
    if (id == "ending_battle") {
        battlePath_ = true;
        unlockIteration(7);
    }
}

const std::vector<std::string>& World::completedEndings() const {
    return completedEndings_;
}

int World::unlockedIteration() const {
    return unlockedIteration_;
}

void World::unlockIteration(int n) {
    if (n > unlockedIteration_) {
        unlockedIteration_ = n;
    }
}

std::vector<std::string> World::splitList(const std::string& raw) {
    std::vector<std::string> out;
    std::string item;
    for (std::size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == ',') {
            if (!item.empty()) {
                out.push_back(item);
                item.clear();
            }
        } else {
            item.push_back(raw[i]);
        }
    }
    if (!item.empty()) {
        out.push_back(item);
    }
    return out;
}

std::string World::joinList(const std::vector<std::string>& items) {
    std::string out;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i > 0) {
            out += ",";
        }
        out += items[i];
    }
    return out;
}

bool World::load() {
    std::ifstream in(gameDataFile("saves/progress.txt").c_str());
    if (!in) {
        return false;
    }

    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') {
            line.erase(line.size() - 1);
        }
        if (line.empty() || line[0] == '#') {
            continue;
        }
        const std::string::size_type eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        const std::string key = line.substr(0, eq);
        const std::string value = line.substr(eq + 1);
        if (key == "has_sword") {
            hasSword_ = (value == "1");
        } else if (key == "has_coin_pouch") {
            hasCoinPouch_ = (value == "1");
        } else if (key == "has_armor") {
            hasArmor_ = (value == "1");
        } else if (key == "orcs_guarding") {
            orcsGuarding_ = (value == "1");
        } else if (key == "traps_activated") {
            trapsActivated_ = (value == "1");
        } else if (key == "current_ending") {
            currentEnding_ = value;
        } else if (key == "completed") {
            completedEndings_ = splitList(value);
        } else if (key == "unlocked_iteration") {
            std::istringstream iss(value);
            iss >> unlockedIteration_;
            if (unlockedIteration_ < 1) {
                unlockedIteration_ = 1;
            }
        } else if (key == "battle_path") {
            battlePath_ = (value == "1");
        }
    }
    return true;
}

bool World::save() const {
    std::ofstream out(gameDataFile("saves/progress.txt").c_str());
    if (!out) {
        return false;
    }
    out << "# Прогресс игры «Письмо короля» (key=value)\n";
    out << "has_sword=" << (hasSword_ ? 1 : 0) << "\n";
    out << "has_coin_pouch=" << (hasCoinPouch_ ? 1 : 0) << "\n";
    out << "has_armor=" << (hasArmor_ ? 1 : 0) << "\n";
    out << "orcs_guarding=" << (orcsGuarding_ ? 1 : 0) << "\n";
    out << "traps_activated=" << (trapsActivated_ ? 1 : 0) << "\n";
    out << "current_ending=" << currentEnding_ << "\n";
    out << "completed=" << joinList(completedEndings_) << "\n";
    out << "unlocked_iteration=" << unlockedIteration_ << "\n";
    out << "battle_path=" << (battlePath_ ? 1 : 0) << "\n";
    return true;
}
