#ifndef DHT_TASK_H
#define DHT_TASK_H

#include <Arduino.h>
#include "DHT/SensDHT.h"

class DHTTask {
public:
    DHTTask(MyDHT &dht);

    void startTask();
    void stopTask();
    bool isRunning() const;

    float getTemperature();   // Hanya nilai suhu
    float getHumidity();      // Hanya nilai kelembaban
    bool isValid();           // Status pembacaan

private:
    MyDHT &_dht;
    TaskHandle_t _taskHandle;
    bool _running;

    float _lastTemp;
    float _lastHumidity;
    bool _valid;

    static void taskFunction(void *parameters);
};

#endif
