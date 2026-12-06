#ifndef KINGS_LETTER_PATH_UTIL_H
#define KINGS_LETTER_PATH_UTIL_H

#include <fstream>
#include <string>

// Пути к ресурсам без std::filesystem (на старых Apple Clang бывают проблемы).
// Сначала ищем относительно текущей папки, затем — GAME_DATA_DIR из CMake.
inline std::string gameDataFile(const std::string& relativeInsideGameData) {
    const std::string local = std::string("game_data/") + relativeInsideGameData;
    std::ifstream probe(local.c_str());
    if (probe.good()) {
        return local;
    }
#ifdef GAME_DATA_DIR
    return std::string(GAME_DATA_DIR) + "/" + relativeInsideGameData;
#else
    return local;
#endif
}

#endif
