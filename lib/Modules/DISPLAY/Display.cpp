#include <Arduino.h>
#include "Display.h"

LcdDisplay::LcdDisplay(uint8_t address, uint8_t cols, uint8_t rows)
    : _lcd(address, cols, rows), _cols(cols), _rows(rows) {}

void LcdDisplay::begin() {
    _lcd.init();
    _lcd.backlight();
    _lcd.clear();
}

void LcdDisplay::clear() {
    _lcd.clear();
}

void LcdDisplay::print(uint8_t col, uint8_t row, const String &text) {
    _lcd.setCursor(col, row);
    _lcd.print("                ");
    _lcd.setCursor(col, row);
    _lcd.print(text);
}

void LcdDisplay::printCenter(uint8_t row, const String &text) {
    int spaces = (_cols - text.length()) / 2;
    if (spaces < 0) spaces = 0;
    _lcd.setCursor(spaces, row);
    _lcd.print("                ");
    _lcd.setCursor(spaces, row);
    _lcd.print(text);
}

void LcdDisplay::printBig(const String &line1, const String &line2) {
    clear();
    printCenter(0, line1);
    if (_rows > 1) printCenter(1, line2);
}

void LcdDisplay::backlight(bool enable) {
    if (enable) _lcd.backlight();
    else _lcd.noBacklight();
}
