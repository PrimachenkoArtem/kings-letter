#ifndef KINGS_LETTER_WINDOW_H
#define KINGS_LETTER_WINDOW_H

#include "Colors.h"

#include <iostream>
#include <string>

// «Оконный класс» консоли: вывод через ANSI escape-коды.
// Все методы inline — отдельный .cpp не нужен (требование задания).
// Кроссплатформенно: macOS, Linux, Windows 10+ (Windows Terminal / VT).
class Window {
public:
    // Очистка экрана и курсор в левый верхний угол.
    inline void clear() {
        std::cout << "\033[2J\033[H" << std::flush;
    }

    // Установка цвета по целому коду (см. ColorCode в Colors.h).
    inline void setColor(int color) {
        switch (color) {
            case ColorRed:    std::cout << COLOR_RED; break;
            case ColorGreen:  std::cout << COLOR_GREEN; break;
            case ColorYellow: std::cout << COLOR_YELLOW; break;
            case ColorBlue:   std::cout << COLOR_BLUE; break;
            case ColorOrange: std::cout << COLOR_ORANGE; break;
            case ColorGray:   std::cout << COLOR_GRAY; break;
            case ColorWhite:  std::cout << COLOR_WHITE; break;
            default:          std::cout << COLOR_RESET; break;
        }
    }

    inline void resetColor() {
        std::cout << COLOR_RESET << std::flush;
    }

    // Вывод текста в координатах. ANSI: строка;колонка, нумерация с 1.
    inline void printAt(int x, int y, const std::string& text) {
        std::cout << "\033[" << y << ";" << x << "H" << text;
    }

    // Рамка из символов + - * |  (x,y — левый верх, w×h включая рамку).
    inline void drawFrame(int x, int y, int w, int h) {
        if (w < 2 || h < 2) {
            return;
        }

        // Верхняя и нижняя кромки: углы '+', середина '-', стык '*' по центру.
        std::string horiz;
        horiz.push_back('+');
        for (int i = 1; i < w - 1; ++i) {
            horiz.push_back((i == w / 2) ? '*' : '-');
        }
        horiz.push_back('+');

        printAt(x, y, horiz);
        printAt(x, y + h - 1, horiz);

        for (int row = 1; row < h - 1; ++row) {
            printAt(x, y + row, "|");
            printAt(x + w - 1, y + row, "|");
        }
        std::cout << std::flush;
    }

    inline void flush() {
        std::cout << std::flush;
    }
};

#endif
