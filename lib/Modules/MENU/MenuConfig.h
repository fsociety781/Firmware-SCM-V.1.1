#ifndef MENU_ENGINE_H
#define MENU_ENGINE_H

#include <Arduino.h>
#include "DISPLAY/Display.h"
#include "DHTTask/DHTTask.h"
#include "ClockTask/ClockTask.h"
#include "EEPROM_Config.h"

// forward declare agar tidak circular-include
class MqttManager;

class MenuEngine {
public:
    MenuEngine(LcdDisplay &lcd, DHTTask &dhtTask, RTCTask &rtcTask, EEPROMConfig &eeprom);

    void setStatusMode(uint8_t modeId);
    void setButton(uint8_t up, uint8_t dn, uint8_t ok);
    void setDelay(unsigned long tahanDelay);
    void update();

    // Opsi: pasang MQTT supaya menu bisa publish saat SAVE
    void attachMqtt(MqttManager* m) { _mqtt = m; }

    // Submenu editor
    void setNilaiS();
    void setNilaiK();
    void setJadwal(uint8_t i);
    void setTimer();

    bool isInHome() const { return _state == 0; }


private:
    LcdDisplay &_lcd;
    DHTTask &_dhtTask;
    RTCTask &_rtcTask;
    EEPROMConfig &_eeprom;

    // opsional MQTT (boleh null)
    MqttManager* _mqtt = nullptr;

    int _state = 0;
    int _lastState = -1;
    String _statusMode; // untuk tampil di menu

    uint8_t _bUP = 0, _bDN = 0, _bOK = 0;
    unsigned long _tahan = 200;

    inline bool pressed(uint8_t pin) const { return digitalRead(pin) == LOW; }
    void waitRelease(uint8_t pin) const {
        while (digitalRead(pin) == LOW) { vTaskDelay(pdMS_TO_TICKS(5)); }
    }
};

#endif
