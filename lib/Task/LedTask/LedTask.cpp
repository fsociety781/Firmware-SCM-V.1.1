#include "LedTask.h"

LedTask::LedTask(LedIndicator &led)
    : _led(led), _state(LEDSTATE_OFF), _lastMode(LEDSTATE_MODE_1), _taskHandle(nullptr), _otaAnim(false) {}

void LedTask::startTask() {
    if (_taskHandle == nullptr) {
        xTaskCreate(ledTaskFunc, "LedTask", 2048, this, 2, &_taskHandle);
    }
}
void LedTask::stopTask() {
    if (_taskHandle != nullptr) {
        vTaskDelete(_taskHandle);
        _taskHandle = nullptr;
    }
}

void LedTask::setProvisioningNeeded()   { _state = LEDSTATE_NEED_PROVISIONING; }
void LedTask::setProvisioningSuccess()  { _state = LEDSTATE_PROVISIONING_SUCCESS; }
void LedTask::setWifiConnecting()       { _state = LEDSTATE_WIFI_CONNECTING; }
void LedTask::setWifiConnected()        { _state = LEDSTATE_WIFI_CONNECTED; }
void LedTask::setWifiDisconnected()     { _state = LEDSTATE_WIFI_DISCONNECTED; }
void LedTask::setWifiReset()            { _state = LEDSTATE_WIFI_RESET; }
void LedTask::setOffline()              { _state = LEDSTATE_WIFI_OFFLINE; }
void LedTask::setOtaStart()             { _state = LEDSTATE_OTA; _otaAnim = true; }
void LedTask::setOtaDone()              { _otaAnim = false; _state = _lastMode; }
void LedTask::setMode(uint8_t mode) {
    switch (mode) {
        case 1: _lastMode = LEDSTATE_MODE_1; break;
        case 2: _lastMode = LEDSTATE_MODE_2; break;
        case 3: _lastMode = LEDSTATE_MODE_3; break;
        default: _lastMode = LEDSTATE_MODE_1; break;
    }
    _state = _lastMode;
}

void LedTask::ledTaskFunc(void *params) {
    LedTask *self = static_cast<LedTask*>(params);
    LedState lastState = LEDSTATE_OFF;
    unsigned long stateStart = millis();

    for (;;) {
        if (self->_state != lastState) {
            stateStart = millis();
            lastState = self->_state;
        }
        switch (self->_state) {
            case LEDSTATE_NEED_PROVISIONING:
                self->_led.blink(255, 140, 0, 500, 3); // Oranye blink
                vTaskDelay(pdMS_TO_TICKS(1000));
                break;
            case LEDSTATE_PROVISIONING_SUCCESS:
                self->_led.fade(0, 255, 0, 1300, 1); // Hijau fade
                vTaskDelay(pdMS_TO_TICKS(1000));
                self->_state = LEDSTATE_WIFI_CONNECTING;
                break;
            case LEDSTATE_WIFI_CONNECTING:
                self->_led.fade(255, 0, 0, 1300, 1); // Merah fade
                vTaskDelay(pdMS_TO_TICKS(20));
                break;
            case LEDSTATE_WIFI_CONNECTED:
                self->_led.setColor(0, 255, 0); // Hijau
                if (millis() - stateStart > 1200) {
                    self->_state = self->_lastMode;
                }
                vTaskDelay(pdMS_TO_TICKS(100));
                break;
            case LEDSTATE_WIFI_DISCONNECTED:
                self->_led.setColor(255, 0, 0); // Merah
                vTaskDelay(pdMS_TO_TICKS(200));
                break;
            case LEDSTATE_WIFI_OFFLINE:
                self->_led.blink(255, 140, 0, 350, 2); // Oranye blink lambat
                vTaskDelay(pdMS_TO_TICKS(500));
                break;
            case LEDSTATE_WIFI_RESET:
                self->_led.blink(0, 255, 255, 120, 5); // Cyan blink
                self->_state = LEDSTATE_WIFI_CONNECTING;
                break;
            case LEDSTATE_OTA:
                if (self->_otaAnim) {
                    self->_led.fade(255, 140, 0, 1300, 1); // Oranye fade
                }
                vTaskDelay(pdMS_TO_TICKS(10));
                break;
            case LEDSTATE_MODE_1: self->_led.setColor(0, 0, 255);  vTaskDelay(pdMS_TO_TICKS(200)); break;
            case LEDSTATE_MODE_2: self->_led.setColor(255,255, 0); vTaskDelay(pdMS_TO_TICKS(200)); break;
            case LEDSTATE_MODE_3: self->_led.setColor(255, 0,255); vTaskDelay(pdMS_TO_TICKS(200)); break;
            default: self->_led.off(); vTaskDelay(pdMS_TO_TICKS(200)); break;
        }
    }
}
