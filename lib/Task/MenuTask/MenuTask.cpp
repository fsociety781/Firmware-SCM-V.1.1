#include "MenuTask.h"

void MenuTask::start() {
  if (_handle) return; // sudah jalan

  xTaskCreatePinnedToCore(
    taskFunc,
    "MenuTask",
    _stackWords,
    this,
    _prio,
    &_handle,
    _core
  );
}

void MenuTask::stop() {
  if (_handle) {
    vTaskDelete(_handle);
    _handle = nullptr;
  }
}

void MenuTask::taskFunc(void *pv) {
  auto *self = static_cast<MenuTask*>(pv);
  const TickType_t delayTicks = pdMS_TO_TICKS(self->_periodMs);

  for (;;) {
    self->_menu.update();
    vTaskDelay(delayTicks);
  }
}
