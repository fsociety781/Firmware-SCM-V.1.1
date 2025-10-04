#ifndef LCD_DISPLAY_H
#define LCD_DISPLAY_H

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>

class LcdDisplay {
public:
    LcdDisplay(uint8_t address = 0x27, uint8_t cols = 16, uint8_t rows = 2);

    void begin();
    void clear();
    void print(uint8_t col, uint8_t row, const String &text);
    void printCenter(uint8_t row, const String &text);
    void printBig(const String &line1, const String &line2 = "");
    void backlight(bool enable = true); 

private:
    LiquidCrystal_I2C _lcd;
    uint8_t _cols;
    uint8_t _rows;
};

#endif
