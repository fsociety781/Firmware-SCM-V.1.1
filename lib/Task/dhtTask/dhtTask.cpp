#include <Arduino.h>
#include "dhtTask.h"

DHTTask::DHTTask(MyDHT &dht)
    : _dht(dht), _taskHandle(NULL), _running(false),
      _lastTemp(0), _lastHumidity(0), _valid(false) {}

void DHTTask::startTask() {
    if (!_running) {
        _running = true;
        xTaskCreate(taskFunction, "DHTTask", 2048, this, 3, &_taskHandle);
    }
}

void DHTTask::stopTask() {
    if (_running && _taskHandle != NULL) {
        _running = false;
        vTaskDelete(_taskHandle);
        _taskHandle = NULL;
    }
}

bool DHTTask::isRunning() const { return _running; }

float DHTTask::getTemperature() { return _lastTemp; }
float DHTTask::getHumidity()    { return _lastHumidity; }
bool  DHTTask::isValid()        { return _valid; }

void DHTTask::taskFunction(void *parameters) {
    DHTTask *self = static_cast<DHTTask *>(parameters);
    for (;;) {
        if (!self->_running) break;

        self->_dht.update();
        self->_lastTemp     = self->_dht.getTemperature();
        self->_lastHumidity = self->_dht.getHumidity();
        self->_valid        = self->_dht.isValid();

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
    vTaskDelete(nullptr);
}
