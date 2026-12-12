#include "Scene.h"

#include "PathUtil.h"

#include <fstream>
#include <sstream>

static std::string stripCr(std::string line) {
    if (!line.empty() && line[line.size() - 1] == '\r') {
        line.erase(line.size() - 1);
    }
    return line;
}

static std::string trim(const std::string& s) {
    std::size_t a = 0;
    while (a < s.size() && (s[a] == ' ' || s[a] == '\t')) {
        ++a;
    }
    std::size_t b = s.size();
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t')) {
        --b;
    }
    return s.substr(a, b - a);
}

bool SceneBook::loadFromFile(const std::string& path) {
    scenes_.clear();
    std::ifstream in(path.c_str());
    if (!in) {
        return false;
    }

    Scene current;
    bool has = false;
    std::string line;
    while (std::getline(in, line)) {
        line = stripCr(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        if (line.size() >= 7 && line[0] == '[' && line.find("[scene:") == 0) {
            if (has && !current.id.empty()) {
                scenes_[current.id] = current;
            }
            current = Scene();
            const std::string::size_type end = line.find(']');
            current.id = line.substr(7, end == std::string::npos ? std::string::npos : end - 7);
            has = true;
            continue;
        }
        const std::string::size_type eq = line.find('=');
        if (eq == std::string::npos || !has) {
            continue;
        }
        const std::string key = trim(line.substr(0, eq));
        const std::string value = line.substr(eq + 1);
        if (key == "type") {
            current.type = value;
        } else if (key == "title") {
            current.title = value;
        } else if (key == "location") {
            current.location = value;
        } else if (key == "ascii") {
            current.ascii = value;
        } else if (key == "text") {
            if (!current.text.empty()) {
                current.text += "\n";
            }
            current.text += value;
        } else if (key == "fail_ending") {
            current.fail_ending = value;
        } else if (key == "win_ending") {
            current.win_ending = value;
        } else if (key == "ok_next") {
            current.ok_next = value;
        } else if (key == "fail_next") {
            current.fail_next = value;
        } else if (key == "actions") {
            // Формат: id:подпись:next=sceneId  или  id:подпись:ending=endingId
            // Несколько действий — несколько строк actions=
            SceneAction a;
            std::string rest = value;
            const std::string::size_type p1 = rest.find(':');
            if (p1 == std::string::npos) {
                continue;
            }
            a.id = rest.substr(0, p1);
            rest = rest.substr(p1 + 1);
            const std::string::size_type p2 = rest.find(':');
            if (p2 == std::string::npos) {
                a.label = rest;
            } else {
                a.label = rest.substr(0, p2);
                const std::string tail = rest.substr(p2 + 1);
                if (tail.find("ending=") == 0) {
                    a.ending = tail.substr(7);
                } else if (tail.find("next=") == 0) {
                    a.next = tail.substr(5);
                } else {
                    a.next = tail;
                }
            }
            current.actions.push_back(a);
        }
    }
    if (has && !current.id.empty()) {
        scenes_[current.id] = current;
    }
    return !scenes_.empty();
}

const Scene* SceneBook::find(const std::string& id) const {
    std::map<std::string, Scene>::const_iterator it = scenes_.find(id);
    if (it == scenes_.end()) {
        return 0;
    }
    return &it->second;
}

std::string SceneBook::loadAscii(const std::string& name) const {
    if (name.empty()) {
        return "";
    }
    std::ifstream in(gameDataFile(std::string("ascii/") + name + ".txt").c_str());
    if (!in) {
        return "";
    }
    std::ostringstream oss;
    oss << in.rdbuf();
    return oss.str();
}

std::string SceneBook::loadEnding(const std::string& id) const {
    std::ifstream in(gameDataFile(std::string("endings/") + id + ".txt").c_str());
    if (!in) {
        return "Концовка не найдена: " + id;
    }
    std::ostringstream oss;
    oss << in.rdbuf();
    return oss.str();
}
