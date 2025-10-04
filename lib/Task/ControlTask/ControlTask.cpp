#include "ControlTask.h"

ControlTask::ControlTask(DHTTask &dht, EEPROMConfig &eeprom, MenuEngine &menu,
                         uint8_t fanPin, uint8_t pumpPin,
                         uint8_t btnUpPin, uint8_t btnDnPin,
                         bool relayActiveLow)
: _dht(dht), _eeprom(eeprom), _menu(menu),
  _fanPin(fanPin), _pumpPin(pumpPin),
  _btnUp(btnUpPin), _btnDn(btnDnPin),
  _relayActiveLow(relayActiveLow) {

  pinMode(_fanPin, OUTPUT);
  pinMode(_pumpPin, OUTPUT);
  pinMode(_btnUp, INPUT_PULLUP);
  pinMode(_btnDn, INPUT_PULLUP);

  // default OFF
  _applyFan(false);
  _applyPump(false);

  // load awal
  _loadSetpoints();
  _mode = _readModeFromEEPROM();
}

void ControlTask::startTask(uint16_t periodMs, UBaseType_t prio, uint32_t stackWords, BaseType_t core) {
  if (_running) return;
  _running = true;
  xTaskCreatePinnedToCore(
    [](void* p){ static_cast<ControlTask*>(p)->taskFunc(p); },
    "ControlTask",
    stackWords, this, prio, &_handle, core
  );
}

void ControlTask::stopTask() {
  if (!_running) return;
  vTaskDelete(_handle);
  _handle = nullptr;
  _running = false;
}

bool ControlTask::isRunning() const { return _running; }

void ControlTask::taskFunc(void *param) {
  auto *self = static_cast<ControlTask*>(param);
  const TickType_t period = pdMS_TO_TICKS(100); // default 100ms
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    self->loopOnce();
    vTaskDelayUntil(&last, period);
  }
}

void ControlTask::loopOnce() {
  // muat setpoint & mode bila ada perubahan (opsional: bisa cache & deteksi perubahan)
  _loadSetpoints();
  _mode = _readModeFromEEPROM();

  // tombol hanya diperbolehkan ketika di layar HOME
  bool allowButtons = _menu.isInHome();
  _scanButtons(allowButtons);

  // algoritma kontrol (jalan selalu, kecuali Manual hanya mengikuti tombol)
  float t = _dht.getTemperature();
  float h = _dht.getHumidity();
  bool  ok = _dht.isValid();

  if (_mode == MODE_MANUAL) {
    // tidak ada aksi otomatis
    return;
  }

  if (!ok || isnan(t) || isnan(h)) {
    // data tidak valid -> matikan kedua aktuator (atau abaikan)
    _applyFan(false);
    _applyPump(false);
    return;
  }

  // AUTO & HYBRID (di HYBRID, tombol sudah bisa toggle ketika home;
  // di sini tetap berikan kontrol algoritma sebagai baseline.
  // Kalau mau override persist, tombol sudah langsung set _fanOn/_pumpOn)
  if (_mode == MODE_AUTO || _mode == MODE_HYBRID) {
    // Fan: ON jika suhu >= MinS, OFF jika <= MidS, else OFF (sesuai kode lama)
    bool fanAuto = (t >= _sMin) ? true : (t <= _sMid ? false : false);
    // Pump: ON jika RH <= MinK, OFF jika >= MidK, else OFF
    bool pumpAuto = (h <= _kMin) ? true : (h >= _kMid ? false : false);

    // Di HYBRID, jika tombol ditekan saat HOME, _scanButtons sudah atur _fanOn/_pumpOn.
    // Kita anggap tombol adalah "final say" saat ditekan, tapi algoritma terus meng-update baseline,
    // jadi kalau kamu ingin tombol override bertahan beberapa waktu, bisa tambahkan timer override sendiri.
    if (_mode == MODE_AUTO) {
      _applyFan(fanAuto);
      _applyPump(pumpAuto);
    } else {
      // HYBRID: jika user tidak sedang di HOME (tidak bisa tekan), masih boleh ikut auto.
      // Ketika user di HOME & menekan tombol, nilainya langsung diterapkan via _scanButtons().
      if (!allowButtons) {
        _applyFan(fanAuto);
        _applyPump(pumpAuto);
      }
    }
  }
}

void ControlTask::_loadSetpoints() {
  // gunakan field string di EEPROMConfig sesuai implementasimu
  int v;

  v = _eeprom.loadField("MinS"); if (v >= 0 && v <= 60) _sMin = v;
  v = _eeprom.loadField("MidS"); if (v >= 0 && v <= 60) _sMid = v;
  v = _eeprom.loadField("MinK"); if (v >= 0 && v <= 100) _kMin = v;
  v = _eeprom.loadField("MidK"); if (v >= 0 && v <= 100) _kMid = v;
}

ControlTask::ControlMode ControlTask::_readModeFromEEPROM() const {
  // di versi lamamu: Mode.statusModeW = EEPROM.read(Address.addresMode);
  // di EEPROMConfig versi OOP kamu gunakan "ModeW" (misal 1/2/3)
  int m = _eeprom.loadField("Mode");
  Serial.printf("ControlTask: ModeW=%d\n", m);
  if (m < 1 || m > 3) m = 2; // default AUTO
  return static_cast<ControlTask::ControlMode>(m);
}

void ControlTask::_applyFan(bool on) {
  _fanOn = on;
  digitalWrite(_fanPin, _isRelayOnLevel(on) ? LOW : HIGH);
  // catatan: _isRelayOnLevel() memberi "level aktif" terhadap relay.
  // Lalu dikonversi ke LOW/HIGH di sini agar jelas.
}

void ControlTask::_applyPump(bool on) {
  _pumpOn = on;
  digitalWrite(_pumpPin, _isRelayOnLevel(on) ? LOW : HIGH);
}

void ControlTask::_scanButtons(bool allowControl) {
  // baca tombol (pullup)
  bool upNow = digitalRead(_btnUp);   // HIGH=idle, LOW=pressed
  bool dnNow = digitalRead(_btnDn);

  uint32_t ms = millis();

  // Rising/Falling edge UP
  if (upNow != _lastUp && (ms - _lastUpMs) > _debounce) {
    _lastUpMs = ms;
    // kita hanya peduli "press" (LOW)
    if (!upNow && allowControl) {
      // toggle FAN
      _applyFan(!_fanOn);
    }
    _lastUp = upNow;
  }

  // DN
  if (dnNow != _lastDn && (ms - _lastDnMs) > _debounce) {
    _lastDnMs = ms;
    if (!dnNow && allowControl) {
      // toggle PUMP
      _applyPump(!_pumpOn);
    }
    _lastDn = dnNow;
  }
}

String ControlTask::currentModeString() const {
  switch (_mode) {
    case MODE_MANUAL: return "Manual";
    case MODE_AUTO:   return "Auto";
    case MODE_HYBRID: return "Hybrid";
  }
  return "-";
}

void ControlTask::setMode(ControlMode m) {
  _mode = m;
}
