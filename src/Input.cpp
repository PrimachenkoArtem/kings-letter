#include "Input.h"

#include <iostream>
#include <string>

#ifdef _WIN32
// Не подключаем <conio.h>: функция есть в CRT MSVC и MinGW.
extern "C" int _getch(void);
#else
#include <termios.h>
#include <unistd.h>

namespace {
termios g_originalTermios;
bool g_hasOriginal = false;
}  // namespace
#endif

#ifndef _WIN32
Input::Input() : rawEnabled_(false) {
    enableRaw();
}

Input::~Input() {
    disableRaw();
}

void Input::enableRaw() {
    termios current;
    if (tcgetattr(STDIN_FILENO, &current) != 0) {
        return;
    }
    g_originalTermios = current;
    g_hasOriginal = true;
    termios raw = current;
    raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) == 0) {
        rawEnabled_ = true;
    }
}

void Input::disableRaw() {
    if (!rawEnabled_ || !g_hasOriginal) {
        return;
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &g_originalTermios);
    rawEnabled_ = false;
}

Input::Event Input::read() {
    Event e;
    e.key = KeyNone;
    e.ch = 0;

    unsigned char c = 0;
    if (::read(STDIN_FILENO, &c, 1) != 1) {
        return e;
    }

    if (c == '\n' || c == '\r') {
        e.key = KeyEnter;
        return e;
    }
    if (c == 27) {
        unsigned char seq[2] = {0, 0};
        if (::read(STDIN_FILENO, &seq[0], 1) != 1) {
            e.key = KeyEscape;
            return e;
        }
        if (::read(STDIN_FILENO, &seq[1], 1) != 1) {
            e.key = KeyEscape;
            return e;
        }
        if (seq[0] == '[') {
            if (seq[1] == 'A') e.key = KeyUp;
            else if (seq[1] == 'B') e.key = KeyDown;
            else if (seq[1] == 'C') e.key = KeyRight;
            else if (seq[1] == 'D') e.key = KeyLeft;
            else e.key = KeyEscape;
        } else {
            e.key = KeyEscape;
        }
        return e;
    }

    if (c == 'w' || c == 'W') {
        e.key = KeyUp;
        return e;
    }
    if (c == 's' || c == 'S') {
        e.key = KeyDown;
        return e;
    }
    if (c == 'a' || c == 'A') {
        e.key = KeyLeft;
        return e;
    }
    if (c == 'd' || c == 'D') {
        e.key = KeyRight;
        return e;
    }

    e.key = KeyChar;
    e.ch = static_cast<char>(c);
    return e;
}

std::string Input::readLine() {
    disableRaw();
    std::cout << std::flush;
    std::string line;
    std::getline(std::cin, line);
    if (!line.empty() && line[line.size() - 1] == '\r') {
        line.erase(line.size() - 1);
    }
    enableRaw();
    return line;
}

#else

Input::Input() {}

Input::~Input() {}

Input::Event Input::read() {
    Event e;
    e.key = KeyNone;
    e.ch = 0;

    int c = _getch();
    if (c == 13 || c == 10) {
        e.key = KeyEnter;
        return e;
    }
    if (c == 27) {
        e.key = KeyEscape;
        return e;
    }
    // Стрелки в консоли Windows приходят как 0/224 + код.
    if (c == 0 || c == 224) {
        int c2 = _getch();
        if (c2 == 72) e.key = KeyUp;
        else if (c2 == 80) e.key = KeyDown;
        else if (c2 == 75) e.key = KeyLeft;
        else if (c2 == 77) e.key = KeyRight;
        return e;
    }
    if (c == 'w' || c == 'W') {
        e.key = KeyUp;
        return e;
    }
    if (c == 's' || c == 'S') {
        e.key = KeyDown;
        return e;
    }
    if (c == 'a' || c == 'A') {
        e.key = KeyLeft;
        return e;
    }
    if (c == 'd' || c == 'D') {
        e.key = KeyRight;
        return e;
    }
    e.key = KeyChar;
    e.ch = static_cast<char>(c);
    return e;
}

std::string Input::readLine() {
    std::cout << std::flush;
    std::string line;
    std::getline(std::cin, line);
    if (!line.empty() && line[line.size() - 1] == '\r') {
        line.erase(line.size() - 1);
    }
    return line;
}

#endif
