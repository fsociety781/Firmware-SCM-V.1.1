#include <Arduino.h>
#include "WifiManagerTask.h"
#include <WiFi.h>

// Init static
LedTask* WifiManagerTask::_staticLedTask = nullptr;

WifiManagerTask::WifiManagerTask(LedTask &ledTask)
    : _wm(), _ledTask(ledTask), _taskHandle(nullptr), _state(WIFI_STATE_INIT),
      _connected(false), _offline(false), _lastTry(0), _offlineAt(0) {
    _staticLedTask = &_ledTask;
}

void WifiManagerTask::begin(const char *apName, const char *apPassword) {
    // Synchronous, blocking only for legacy support
    _wm.setAPCallback(_apCallback);
    _wm.setSaveConfigCallback(_saveConfigCallback);

    if (_staticLedTask) _staticLedTask->setWifiConnecting();

    if (!_wm.autoConnect(apName, apPassword)) {
        Serial.println("Gagal connect, restart ESP...");
        if (_staticLedTask) _staticLedTask->setWifiDisconnected();
        delay(200);
        ESP.restart();
    }
    Serial.print("WiFi connected! IP: ");
    Serial.println(WiFi.localIP());
    if (_staticLedTask) _staticLedTask->setWifiConnected();
}

void WifiManagerTask::startTask(const char *apName, const char *apPassword) {
    if (_taskHandle == nullptr) {
        // Simpan nama AP kalau mau custom, atau hardcode
        xTaskCreate(wifiTaskFunc, "WifiManagerTask", 4096, this, 1, &_taskHandle);
    }
}

void WifiManagerTask::stopTask() {
    if (_taskHandle != nullptr) {
        vTaskDelete(_taskHandle);
        _taskHandle = nullptr;
    }
}

bool WifiManagerTask::isConnected() const { return _connected; }
bool WifiManagerTask::isOffline() const { return _offline; }

void WifiManagerTask::_apCallback(WiFiManager *myWM) {
    Serial.println("[WiFiManager] Masuk ke AP Mode. Silakan konekkan WiFi.");
    if (_staticLedTask) _staticLedTask->setWifiConnecting();
}

void WifiManagerTask::_saveConfigCallback() {
    Serial.println("[WiFiManager] Konfigurasi WiFi tersimpan.");
    if (_staticLedTask) _staticLedTask->setWifiConnected();
}

void WifiManagerTask::wifiTaskFunc(void *params) {
    WifiManagerTask *self = static_cast<WifiManagerTask*>(params);

    for (;;) {
        switch (self->_state) {
            case WIFI_STATE_INIT:
                self->_wm.setAPCallback(_apCallback);
                self->_wm.setSaveConfigCallback(_saveConfigCallback);
                if (_staticLedTask) _staticLedTask->setWifiConnecting();
                self->_state = WIFI_STATE_CONNECTING;
                self->_lastTry = millis();
                break;

            case WIFI_STATE_CONNECTING: {
                bool res = self->_wm.autoConnect("ESP32_Setup");
                if (res) {
                    self->_connected = true;
                    self->_offline = false;
                    if (_staticLedTask) _staticLedTask->setWifiConnected();
                    self->_state = WIFI_STATE_CONNECTED;
                } else {
                    self->_connected = false;
                    self->_offline = false;
                    if (_staticLedTask) _staticLedTask->setWifiDisconnected();
                    self->_state = WIFI_STATE_DISCONNECTED;
                    self->_lastTry = millis();
                }
                break;
            }

            case WIFI_STATE_CONNECTED:
                if (WiFi.status() != WL_CONNECTED) {
                    self->_connected = false;
                    if (_staticLedTask) _staticLedTask->setWifiDisconnected();
                    self->_state = WIFI_STATE_DISCONNECTED;
                    self->_lastTry = millis();
                }
                vTaskDelay(pdMS_TO_TICKS(400));
                break;

            case WIFI_STATE_DISCONNECTED:
                if (millis() - self->_lastTry < self->_reconnectWindow) {
                    if (WiFi.status() == WL_CONNECTED) {
                        self->_connected = true;
                        if (_staticLedTask) _staticLedTask->setWifiConnected();
                        self->_state = WIFI_STATE_CONNECTED;
                    } else {
                        WiFi.reconnect();
                        if (_staticLedTask) _staticLedTask->setWifiConnecting();
                    }
                    vTaskDelay(pdMS_TO_TICKS(1200));
                } else {
                    // Offline fallback
                    self->_offline = true;
                    if (_staticLedTask) _staticLedTask->setOffline();
                    self->_state = WIFI_STATE_OFFLINE;
                    self->_offlineAt = millis();
                }
                break;

            case WIFI_STATE_OFFLINE:
                // Cek tiap 5 detik, reconnect jika jaringan balik
                if (WiFi.status() == WL_CONNECTED) {
                    self->_connected = true;
                    self->_offline = false;
                    if (_staticLedTask) _staticLedTask->setWifiConnected();
                    self->_state = WIFI_STATE_CONNECTED;
                }
                vTaskDelay(pdMS_TO_TICKS(5000));
                break;
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
