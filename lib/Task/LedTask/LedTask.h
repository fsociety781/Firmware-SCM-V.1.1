#ifndef LED_TASK_H
#define LED_TASK_H

#include <Arduino.h>
#include "LED/LedIndi.h"

enum LedState {
    LEDSTATE_OFF = 0,
    LEDSTATE_NEED_PROVISIONING,
    LEDSTATE_PROVISIONING_SUCCESS,
    LEDSTATE_WIFI_CONNECTING,
    LEDSTATE_WIFI_CONNECTED,
    LEDSTATE_WIFI_DISCONNECTED,
    LEDSTATE_WIFI_OFFLINE, 
    LEDSTATE_MODE_1,
    LEDSTATE_MODE_2,
    LEDSTATE_MODE_3,
    LEDSTATE_WIFI_RESET,
    LEDSTATE_OTA,
};

class LedTask {
public:
    LedTask(LedIndicator &led);
    void startTask();
    void stopTask();

    // Fungsi status/event yang dipanggil dari main/program lain
    void setProvisioningNeeded();
    void setProvisioningSuccess();
    void setWifiConnecting();
    void setWifiConnected();
    void setWifiDisconnected();
    void setOffline(); 
    void setWifiReset();
    void setOtaStart();
    void setOtaDone();
    void setMode(uint8_t mode);

private:
    LedIndicator &_led;
    LedState _state;
    LedState _lastMode;
    TaskHandle_t _taskHandle;
    bool _otaAnim;
    static void ledTaskFunc(void *params);
};

#endif
