#ifndef CONTROL_TASK_H
#define CONTROL_TASK_H

#include <Arduino.h>
#include "dhtTask/dhtTask.h"
#include "EEPROM_Config.h"
#include "MENU/MenuConfig.h"   // butuh isInHome()

class ControlTask {
public:
  enum ControlMode : uint8_t { MODE_MANUAL = 1, MODE_AUTO = 2, MODE_HYBRID = 3 };

  // activeLow = true jika relay aktif LOW (LOW = ON)
  ControlTask(DHTTask &dht, EEPROMConfig &eeprom, MenuEngine &menu,
              uint8_t fanPin, uint8_t pumpPin,
              uint8_t btnUpPin, uint8_t btnDnPin,
              bool relayActiveLow = true);

  void startTask(uint16_t periodMs = 100, UBaseType_t prio = 1,
                 uint32_t stackWords = 4096, BaseType_t core = 1);
  void stopTask();
  bool isRunning() const;

  // Status (dipakai misal untuk history)
  bool fanOn() const { return _fanOn; }
  bool pumpOn() const { return _pumpOn; }
  String currentModeString() const;   // "Manual"/"Auto"/"Hybrid"

  // Paksa set mode (misal dari MQTT)
  void setMode(ControlMode m);

private:
  static void taskFunc(void *param);
  void loopOnce();

  // helpers
  inline bool _isRelayOnLevel(bool on) const { return _relayActiveLow ? !on : on; }
  inline void _applyFan(bool on);
  inline void _applyPump(bool on);
  void _loadSetpoints();
  ControlMode _readModeFromEEPROM() const;

  // tombol (debounce + edge)
  void _scanButtons(bool allowControl);

private:
  DHTTask       &_dht;
  EEPROMConfig  &_eeprom;
  MenuEngine    &_menu;

  TaskHandle_t   _handle = nullptr;
  bool           _running = false;

  // Pins
  uint8_t _fanPin, _pumpPin, _btnUp, _btnDn;
  bool    _relayActiveLow;

  // state
  bool _fanOn = false;
  bool _pumpOn = false;

  // setpoints
  uint8_t _sMin = 25, _sMid = 27;   // suhu
  uint8_t _kMin = 80, _kMid = 85;   // kelembaban

//   // mode
  ControlMode _mode = MODE_AUTO;

  // tombol
  bool _lastUp = true;  // pull-up default HIGH
  bool _lastDn = true;
  uint32_t _lastUpMs = 0, _lastDnMs = 0;
  const uint16_t _debounce = 40; // ms

  // hybrid override waktu terakhir ditekan (opsional, kalau mau timeout override)
  // pada implementasi ini: tombol selalu langsung toggle (override) ketika di HOME.
};

#endif
