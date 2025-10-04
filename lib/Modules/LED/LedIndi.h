#ifndef LED_INDICATOR_H
#define LED_INDICATOR_H

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

class LedIndicator {
public:
    LedIndicator(uint8_t pin, uint16_t numLeds = 1);
    void begin();
    void setColor(uint8_t r, uint8_t g, uint8_t b);
    void off();
    void blink(uint8_t r, uint8_t g, uint8_t b, uint16_t intervalMs, uint8_t repeat);
    void fade(uint8_t r, uint8_t g, uint8_t b, uint16_t durationMs, uint8_t repeat);

private:
    Adafruit_NeoPixel _leds;
    void _showColor(uint32_t color);
};

#endif
