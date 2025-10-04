#include <Arduino.h>
#include "LedIndi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

LedIndicator::LedIndicator(uint8_t pin, uint16_t numLeds)
    : _leds(numLeds, pin, NEO_GRB + NEO_KHZ800) {}

void LedIndicator::begin() {
    _leds.begin();
    _leds.show();
}

void LedIndicator::_showColor(uint32_t color) {
    for (uint16_t i = 0; i < _leds.numPixels(); i++) {
        _leds.setPixelColor(i, color);
    }
    _leds.show();
}

void LedIndicator::setColor(uint8_t r, uint8_t g, uint8_t b) {
    _showColor(_leds.Color(r, g, b));
}

void LedIndicator::off() {
    _showColor(0);
}

void LedIndicator::blink(uint8_t r, uint8_t g, uint8_t b, uint16_t intervalMs, uint8_t repeat) {
    for (uint8_t i = 0; i < repeat; i++) {
        setColor(r, g, b);
        vTaskDelay(pdMS_TO_TICKS(intervalMs)); // PATCH HERE
        off();
        vTaskDelay(pdMS_TO_TICKS(intervalMs)); // PATCH HERE
    }
}

void LedIndicator::fade(uint8_t r, uint8_t g, uint8_t b, uint16_t durationMs, uint8_t repeat) {
    for (uint8_t rep = 0; rep < repeat; rep++) {
        for (int i = 0; i <= 255; i += 5) {
            setColor((r * i) / 255, (g * i) / 255, (b * i) / 255);
            vTaskDelay(pdMS_TO_TICKS(durationMs / 102)); // PATCH HERE
        }
        for (int i = 255; i >= 0; i -= 5) {
            setColor((r * i) / 255, (g * i) / 255, (b * i) / 255);
            vTaskDelay(pdMS_TO_TICKS(durationMs / 102)); // PATCH HERE
        }
    }
    off();
}
