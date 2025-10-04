#ifndef CLOCK_TASK_H
#define CLOCK_TASK_H

#include <Arduino.h>
#include <RTClib.h> 
#include "RTC/Clock.h"

class RTCTask {
public:
    RTCTask(MyRTC &rtc);

    void startTask();
    void stopTask();
    bool isRunning() const;

    DateTime getNow();
    String getDateTimeString();  // <--- Tambah getter string
    String getFullDateTimeString();

private:
    MyRTC &_rtc;
    TaskHandle_t _taskHandle;
    bool _running;

    DateTime _lastNow, _lastNow2;
    static void taskFunction(void *parameters);
};

#endif
