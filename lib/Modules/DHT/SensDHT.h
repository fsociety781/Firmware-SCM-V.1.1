#ifndef MYDHT_H
#define MYDHT_H

#include <Arduino.h>
#include <DHT.h>

class MyDHT {
public:
    MyDHT(uint8_t pin, uint8_t type);
    void begin();
    void update();                 // Baca sensor dan update cache
    float getTemperature() const;  // Ambil dari cache
    float getHumidity() const;     // Ambil dari cache
    bool isValid() const;          // Cek hasil terakhir valid/tidak

private:
    DHT _dht;
    float _lastTemp;
    float _lastHumidity;
    bool _lastValid;
    unsigned long _lastReadTime;
    const unsigned long _interval = 2000;
};

#endif
