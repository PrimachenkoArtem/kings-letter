#ifndef KINGS_LETTER_INPUT_H
#define KINGS_LETTER_INPUT_H

#include <string>

// Кроссплатформенный ввод без <windows.h>, <conio.h> и Qt.
// POSIX: termios (сырой режим, стрелки как ESC-последовательности).
// Windows: объявляем CRT-функцию _getch без подключения conio.h.

class Input {
public:
    enum Key {
        KeyNone,
        KeyUp,
        KeyDown,
        KeyLeft,
        KeyRight,
        KeyEnter,
        KeyEscape,
        KeyChar
    };

    struct Event {
        Key key;
        char ch;
    };

    Input();
    ~Input();

    Event read();
    // Строка с клавиатуры. На POSIX временно выключает raw-режим и читает через ::read.
    std::string readLine();

private:
#ifdef _WIN32
    // На Windows сырой режим консоли не нужен: _getch читает клавишу сразу.
#else
    bool rawEnabled_;
    void enableRaw();
    void disableRaw();
#endif
};

#endif
