#pragma once
#include <Arduino.h>
#include "MENU/MenuConfig.h"   // path relatif dari folder lib/

class MenuTask {
public:
  // period default 20 ms, prioritas 1, stack 4096 words, jalan di core 1
  explicit MenuTask(MenuEngine &menu,
                    uint16_t periodMs = 20,
                    UBaseType_t prio = 1,
                    uint16_t stackWords = 4096,
                    BaseType_t core = 1)
    : _menu(menu),
      _periodMs(periodMs),
      _prio(prio),
      _stackWords(stackWords),
      _core(core) {}

  void start();
  void stop();
  bool isRunning() const { return _handle != nullptr; }

  void setPeriodMs(uint16_t period) { _periodMs = period; }

private:
  static void taskFunc(void *pv);

  MenuEngine &_menu;
  TaskHandle_t _handle = nullptr;

  uint16_t _periodMs;
  UBaseType_t _prio;
  uint16_t _stackWords;
  BaseType_t _core;
};
