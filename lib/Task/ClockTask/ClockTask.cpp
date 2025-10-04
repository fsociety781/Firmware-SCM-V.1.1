#include "ClockTask.h"

RTCTask::RTCTask(MyRTC &rtc)
    : _rtc(rtc), _taskHandle(nullptr), _running(false), _lastNow() {}

void RTCTask::startTask() {
    if (!_running && _taskHandle == nullptr) {
        _running = true;
        xTaskCreate(taskFunction, "RTCTask", 3072, this, 2, &_taskHandle);
        Serial.println("RTCTask started.");
    }
}

void RTCTask::stopTask() {
    if (_running && _taskHandle != nullptr) {
        _running = false;
        vTaskDelete(_taskHandle);
        _taskHandle = nullptr;
        Serial.println("RTCTask stopped.");
    }
}

bool RTCTask::isRunning() const {
    return _running;
}

DateTime RTCTask::getNow() {
    return _lastNow;
}

String RTCTask::getDateTimeString() {
    DateTime now = _lastNow;
    char buf[20];
    snprintf(buf, sizeof(buf),
             "%02d:%02d %02d/%02d/%02d",
             now.hour(),
             now.minute(),
             now.day(),
             now.month(),
             now.year() % 100   // ambil 2 digit terakhir tahun
    );
    return String(buf);
}


void RTCTask::taskFunction(void *parameters) {
    RTCTask *self = static_cast<RTCTask *>(parameters);

    for (;;) {
        if (!self->_running) {
            break;
        }
        DateTime now = self->_rtc.now();
        self->_lastNow = now;
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    self->_taskHandle = nullptr;
    vTaskDelete(nullptr);
}
