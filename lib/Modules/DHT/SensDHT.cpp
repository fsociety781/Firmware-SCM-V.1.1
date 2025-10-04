#include <Arduino.h>
#include "SensDHT.h"

MyDHT::MyDHT(uint8_t pin, uint8_t type)
    : _dht(pin, type), _lastTemp(NAN), _lastHumidity(NAN), _lastValid(false), _lastReadTime(0) {}

void MyDHT::begin() {
    _dht.begin();
}

void MyDHT::update() {
    unsigned long now = millis();
    if (now - _lastReadTime < _interval) return; // Batasi pembacaan

    float h = _dht.readHumidity();
    float t = _dht.readTemperature();
    _lastHumidity = h;
    _lastTemp = t;
    _lastValid = !(isnan(h) || isnan(t));
    _lastReadTime = now;
}

float MyDHT::getTemperature() const {
    return _lastTemp;
}

float MyDHT::getHumidity() const {
    return _lastHumidity;
}

bool MyDHT::isValid() const {
    return _lastValid;
}
