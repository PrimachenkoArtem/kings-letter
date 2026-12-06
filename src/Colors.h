#ifndef KINGS_LETTER_COLORS_H
#define KINGS_LETTER_COLORS_H

// ANSI-цвета. Работают в Terminal.app, Windows Terminal, большинстве эмуляторов.
// Не зависят от <windows.h>: это обычные управляющие последовательности.

#define COLOR_RESET   "\033[0m"
#define COLOR_RED     "\033[31m"
#define COLOR_GREEN   "\033[32m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_BLUE    "\033[34m"
#define COLOR_ORANGE  "\033[38;5;208m"
#define COLOR_GRAY    "\033[90m"
#define COLOR_WHITE   "\033[97m"

// Целочисленные коды для Window::setColor(int) — удобно передавать из логики.
enum ColorCode {
    ColorReset = 0,
    ColorRed = 1,
    ColorGreen = 2,
    ColorYellow = 3,
    ColorBlue = 4,
    ColorOrange = 5,
    ColorGray = 6,
    ColorWhite = 7
};

#endif
