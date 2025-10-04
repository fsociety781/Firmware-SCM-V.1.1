#ifndef WIFI_MANAGER_TASK_H
#define WIFI_MANAGER_TASK_H

#include <WiFiManager.h>
#include "LedTask/LedTask.h"

enum WifiState {
    WIFI_STATE_INIT = 0,
    WIFI_STATE_CONNECTING,
    WIFI_STATE_CONNECTED,
    WIFI_STATE_DISCONNECTED,
    WIFI_STATE_OFFLINE
};

class WifiManagerTask {
public:
    WifiManagerTask(LedTask &ledTask);

    void begin(const char *apName = "ESP32_Setup", const char *apPassword = nullptr);
    void startTask(const char *apName = "ESP32_Setup", const char *apPassword = nullptr);
    void stopTask();
    bool isConnected() const;
    bool isOffline() const;

private:
    WiFiManager _wm;
    LedTask &_ledTask;
    TaskHandle_t _taskHandle;
    WifiState _state;
    bool _connected;
    bool _offline;
    unsigned long _lastTry;
    unsigned long _offlineAt;
    const unsigned long _reconnectWindow = 30000;

    static LedTask *_staticLedTask;
    static void _apCallback(WiFiManager *myWM);
    static void _saveConfigCallback();
    static void wifiTaskFunc(void *params);
};

#endif
