#include "MenuConfig.h"
#include <RTClib.h>
#include <EEPROM.h>
#include <map>

// tambahkan header MQTT manager & topics (forward declare sudah di .h)
#include "MQTT/MqttConfig.h"
#include "MQTT/Topic.h"

static constexpr uint8_t DISPLAY_COLS = 20;
static String sExit = "Exit";
String statusMode ;

// ===== anti-flicker helpers (sama seperti sebelumnya) =====
namespace {
  struct Key { uint8_t col, row; bool operator<(const Key& o) const {
    return row < o.row || (row == o.row && col < o.col); }};

  static std::map<Key, String> g_cache;
  static uint32_t g_nextRefreshMs = 0;

  String fitWidth(const String &s, uint8_t width = DISPLAY_COLS) {
    if (s.length() >= width) return s.substring(0, width);
    String out = s; out.reserve(width);
    while (out.length() < width) out += ' ';
    return out;
  }

  void printLine(LcdDisplay &lcd, uint8_t col, uint8_t row, const String &text, uint8_t width = DISPLAY_COLS) {
    if (row > 3) return;
    String line = fitWidth(text, width);
    Key k{col, row};
    auto it = g_cache.find(k);
    if (it != g_cache.end() && it->second == line) return;
    g_cache[k] = line;
    lcd.print(col, row, line);
  }

  inline bool isnan_safe(float v) { return isnan(v); }

  void editNumberBlocking(
      LcdDisplay &lcd,
      uint8_t bUP, uint8_t bDN, uint8_t bOK,
      unsigned long tahanDelay,
      const String &titleRow0,
      int &value, int minV, int maxV,
      const char* unit
  ) {
    g_cache.clear();
    for (;;) {
      uint32_t nowMs = millis();
      if (nowMs >= g_nextRefreshMs) {
        g_nextRefreshMs = nowMs + 100;
        printLine(lcd, 0, 0, titleRow0);
        String vstr = "Nilai: " + String(value) + " " + unit;
        printLine(lcd, 0, 1, fitWidth(vstr));
        printLine(lcd, 0, 3, "  UP/DN ubah, OK simpan  ");
      }
      if (digitalRead(bUP) == LOW) {
        delay(tahanDelay); while (digitalRead(bUP) == LOW) {}
        value++; if (value > maxV) value = minV;
        g_cache.clear();
      } else if (digitalRead(bDN) == LOW) {
        delay(tahanDelay); while (digitalRead(bDN) == LOW) {}
        value--; if (value < minV) value = maxV;
        g_cache.clear();
      }
      if (digitalRead(bOK) == LOW) {
        delay(tahanDelay); while (digitalRead(bOK) == LOW) {}
        printLine(lcd, 0, 2, "        Saved!           ");
        delay(600);
        g_cache.clear();
        return;
      }
      vTaskDelay(pdMS_TO_TICKS(10));
    }
  }

  String twoDigit(int v) { char buf[4]; snprintf(buf, sizeof(buf), "%02d", v); return String(buf); }
} // namespace

// ========= ctor & basic =========
MenuEngine::MenuEngine(LcdDisplay &lcd, DHTTask &dhtTask, RTCTask &rtcTask, EEPROMConfig &eeprom)
: _lcd(lcd), _dhtTask(dhtTask), _rtcTask(rtcTask), _eeprom(eeprom) {}

// void MenuEngine::setStatusMode(const String &mode) {
  
 
// }

void MenuEngine::setButton(uint8_t up, uint8_t dn, uint8_t ok) {
  _bUP = up; _bDN = dn; _bOK = ok;
  pinMode(_bUP, INPUT_PULLUP);
  pinMode(_bDN, INPUT_PULLUP);
  pinMode(_bOK, INPUT_PULLUP);
}
void MenuEngine::setDelay(unsigned long tahanDelay) { _tahan = tahanDelay; }

// ========= SetPoint Suhu =========
void MenuEngine::setNilaiS() {
  uint8_t sel = 0; // 0=min, 1=mid, 2=exit

  auto draw = [&]() {
    printLine(_lcd, 0, 0, "       SET SUHU        ");
    printLine(_lcd, 0, 1, (sel==0 ? "->" : "  ") + String("Set Minimal         "));
    printLine(_lcd, 0, 2, (sel==1 ? "->" : "  ") + String("Set Rata-Rata       "));
    printLine(_lcd, 0, 3, (sel==2 ? "->" : "  ") + sExit + "                ");
  };

  g_cache.clear();
  for (;;) {
    uint32_t nowMs = millis();
    if (nowMs >= g_nextRefreshMs) g_nextRefreshMs = nowMs + 250;
    draw();

    if (pressed(_bDN)) { delay(_tahan); waitRelease(_bDN); sel = (sel + 1) % 3; g_cache.clear(); }
    else if (pressed(_bUP)) { delay(_tahan); waitRelease(_bUP); sel = (sel + 2) % 3; g_cache.clear(); }

    if (pressed(_bOK)) {
      delay(_tahan); waitRelease(_bOK);
      if (sel == 2) { g_cache.clear(); return; } // Exit

      int val = (sel==0) ? _eeprom.loadField("MinS") : _eeprom.loadField("MidS");
      if (val < 0 || val > 60) val = (sel==0 ? 25 : 27);

      String title = (sel==0) ? "      SET SUHU MIN     "
                              : "     SET SUHU RATA     ";
      editNumberBlocking(_lcd, _bUP, _bDN, _bOK, _tahan, title, val, 0, 60, "C");

      // save EEPROM
      const char* key = (sel==0 ? "MinS" : "MidS");
      _eeprom.update(key, (uint8_t)val);

      // OPTIONAL publish MQTT
      if (_mqtt) _mqtt->publishSetPoint(key, (uint8_t)val);

      g_cache.clear();
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// ========= SetPoint Kelembaban =========
void MenuEngine::setNilaiK() {
  uint8_t sel = 0;

  auto draw = [&]() {
    printLine(_lcd, 0, 0, "    SET KELEMBABAN     ");
    printLine(_lcd, 0, 1, (sel==0 ? "->" : "  ") + String("Set Minimal         "));
    printLine(_lcd, 0, 2, (sel==1 ? "->" : "  ") + String("Set Rata-Rata       "));
    printLine(_lcd, 0, 3, (sel==2 ? "->" : "  ") + sExit + "                ");
  };

  g_cache.clear();
  for (;;) {
    uint32_t nowMs = millis();
    if (nowMs >= g_nextRefreshMs) g_nextRefreshMs = nowMs + 250;
    draw();

    if (pressed(_bDN)) { delay(_tahan); waitRelease(_bDN); sel = (sel + 1) % 3; g_cache.clear(); }
    else if (pressed(_bUP)) { delay(_tahan); waitRelease(_bUP); sel = (sel + 2) % 3; g_cache.clear(); }

    if (pressed(_bOK)) {
      delay(_tahan); waitRelease(_bOK);
      if (sel == 2) { g_cache.clear(); return; }

      int val = (sel==0) ? _eeprom.loadField("MinK") : _eeprom.loadField("MidK");
      if (val < 0 || val > 100) val = (sel==0 ? 80 : 85);

      String title = (sel==0) ? "       SET RH MIN      "
                              : "      SET RH RATA      ";
      editNumberBlocking(_lcd, _bUP, _bDN, _bOK, _tahan, title, val, 0, 100, "%");

      const char* key = (sel==0 ? "MinK" : "MidK");
      _eeprom.update(key, (uint8_t)val);
      if (_mqtt) _mqtt->publishSetPoint(key, (uint8_t)val);

      g_cache.clear();
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// ========= Jadwal i (1..3) =========
void MenuEngine::setJadwal(uint8_t i) {
  const char* keyH = (i==1) ? "AH1" : (i==2) ? "AH2" : "AH3";
  const char* keyM = (i==1) ? "AM1" : (i==2) ? "AM2" : "AM3";

  int H = _eeprom.loadField(keyH);
  int M = _eeprom.loadField(keyM);
  if (H < 0 || H > 23) H = 0;
  if (M < 0 || M > 59) M = 0;

  uint8_t fokus = 0; // 0: Jam, 1: Menit

  auto draw = [&]() {
    String title = (i==1) ? "    SET JADWAL 1      "
                 : (i==2) ? "    SET JADWAL 2      "
                          : "    SET JADWAL 3      ";
    printLine(_lcd, 0, 0, title);
    String line1 = (fokus==0 ? "->" : "  ");
    line1 += "Jam  : " + twoDigit(H) + "           ";
    String line2 = (fokus==1 ? "->" : "  ");
    line2 += "Menit: " + twoDigit(M) + "           ";
    printLine(_lcd, 0, 1, line1);
    printLine(_lcd, 0, 2, line2);
    printLine(_lcd, 0, 3, (fokus==0) ? "     OK lanjut ke menit " : "        OK simpan       ");
  };

  g_cache.clear();
  for (;;) {
    uint32_t nowMs = millis();
    if (nowMs >= g_nextRefreshMs) g_nextRefreshMs = nowMs + 120;

    draw();

    if (pressed(_bUP)) {
      delay(_tahan); waitRelease(_bUP);
      if (fokus == 0) { H = (H + 1) % 24; } else { M = (M + 1) % 60; }
      g_cache.clear();
    } else if (pressed(_bDN)) {
      delay(_tahan); waitRelease(_bDN);
      if (fokus == 0) { H = (H + 23) % 24; } else { M = (M + 59) % 60; }
      g_cache.clear();
    }

    if (pressed(_bOK)) {
      delay(_tahan); waitRelease(_bOK);
      if (fokus == 0) {
        fokus = 1; g_cache.clear();
      } else {
        _eeprom.update(keyH, (uint8_t)H);
        _eeprom.update(keyM, (uint8_t)M);

        // OPTIONAL publish MQTT → ra ihan/dataSetSchedule{i}
        if (_mqtt) _mqtt->publishSchedule(i, (uint8_t)H, (uint8_t)M);

        printLine(_lcd, 0, 2, "          Saved!        ");
        delay(700);
        g_cache.clear();
        return;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// ========= Timer (Detik → Menit) =========
void MenuEngine::setTimer() {
  const char* keySec = "Sec";
  const char* keyMin = "Min";

  int S = _eeprom.loadField(keySec);
  int M = _eeprom.loadField(keyMin);
  if (S < 0 || S > 59) S = 0;
  if (M < 0 || M > 59) M = 0;

  uint8_t fokus = 0; // 0: Detik, 1: Menit

  auto draw = [&]() {
    printLine(_lcd, 0, 0, "      SET TIMER        ");
    String l1 = (fokus==0 ? "->" : "  "); l1 += "Detik: " + twoDigit(S) + "           ";
    String l2 = (fokus==1 ? "->" : "  "); l2 += "Menit: " + twoDigit(M) + "           ";
    printLine(_lcd, 0, 1, l1);
    printLine(_lcd, 0, 2, l2);
    printLine(_lcd, 0, 3, (fokus==0) ? "     OK lanjut ke menit " : "        OK simpan       ");
  };

  g_cache.clear();
  for (;;) {
    uint32_t nowMs = millis();
    if (nowMs >= g_nextRefreshMs) g_nextRefreshMs = nowMs + 120;

    draw();

    if (pressed(_bUP)) {
      delay(_tahan); waitRelease(_bUP);
      if (fokus == 0) { S = (S + 1) % 60; } else { M = (M + 1) % 60; }
      g_cache.clear();
    } else if (pressed(_bDN)) {
      delay(_tahan); waitRelease(_bDN);
      if (fokus == 0) { S = (S + 59) % 60; } else { M = (M + 59) % 60; }
      g_cache.clear();
    }

    if (pressed(_bOK)) {
      delay(_tahan); waitRelease(_bOK);
      if (fokus == 0) {
        fokus = 1; g_cache.clear();
      } else {
        _eeprom.update(keySec, (uint8_t)S);
        _eeprom.update(keyMin, (uint8_t)M);

        // OPTIONAL publish MQTT → raihan/dataSetPoint/Esp/Timer
        if (_mqtt) _mqtt->publishTimer((uint8_t)S, (uint8_t)M);

        printLine(_lcd, 0, 2, "          Saved!        ");
        delay(700);
        g_cache.clear();
        return;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void MenuEngine::setStatusMode(uint8_t modeId) {
    switch (modeId) {
      case 1: _statusMode = "MANUAL"; break;
      case 2: _statusMode = "AUTO";   break;
      case 3: _statusMode = "HYBRID"; break;
    }
}


// ========= Loop UI utama (tanpa perubahan) =========
void MenuEngine::update() {
  if (_state != _lastState) { _lcd.clear(); _lastState = _state; g_cache.clear(); }

  uint32_t nowMs = millis();
  if (nowMs < g_nextRefreshMs) return;
  g_nextRefreshMs = nowMs + 250;

  String timeStr = _rtcTask.getDateTimeString();
  float suhu = _dhtTask.getTemperature();
  float humi = _dhtTask.getHumidity();
  bool  ok   = _dhtTask.isValid();


  switch (_state) {
    case 0: {
      printLine(_lcd, 0, 0, "Time: " + timeStr);
      if (!ok || isnan_safe(suhu) || isnan_safe(humi)) {
        printLine(_lcd, 0, 1, "Temp: --.- C");
        printLine(_lcd, 0, 2, "Humi: --.- %");
        printLine(_lcd, 0, 3, "     SENSOR ERROR      ");
      } else {
        printLine(_lcd, 0, 1, "Temp: " + String(suhu, 1) + " C");
        printLine(_lcd, 0, 2, "Humi: " + String(humi, 1) + " %");
        printLine(_lcd, 0, 3, "        " + _statusMode + "      ");
      }
      if (pressed(_bOK)) { delay(_tahan); waitRelease(_bOK); _state = 1; }
      break;
    }

    case 1: {
      printLine(_lcd, 0, 0, "->Set SetPoint");
      printLine(_lcd, 0, 1, "  Set Schedule");
      printLine(_lcd, 0, 2, "  Set Timer");
      printLine(_lcd, 0, 3, "  " + sExit);
      if (pressed(_bDN))      { delay(_tahan); waitRelease(_bDN); _state = 2; }
      else if (pressed(_bUP)) { delay(_tahan); waitRelease(_bUP); _state = 4; }
      else if (pressed(_bOK)) { delay(_tahan); waitRelease(_bOK); _state = 5; }
      break;
    }

    case 2: {
      printLine(_lcd, 0, 0, "  Set SetPoint");
      printLine(_lcd, 0, 1, "->Set Schedule");
      printLine(_lcd, 0, 2, "  Set Timer");
      printLine(_lcd, 0, 3, "  " + sExit);
      if (pressed(_bDN))      { delay(_tahan); waitRelease(_bDN); _state = 3; }
      else if (pressed(_bUP)) { delay(_tahan); waitRelease(_bUP); _state = 1; }
      else if (pressed(_bOK)) { delay(_tahan); waitRelease(_bOK); _state = 8; }
      break;
    }

    case 3: {
      printLine(_lcd, 0, 0, "  Set SetPoint");
      printLine(_lcd, 0, 1, "  Set Schedule");
      printLine(_lcd, 0, 2, "->Set Timer");
      printLine(_lcd, 0, 3, "  " + sExit);
      if (pressed(_bDN))      { delay(_tahan); waitRelease(_bDN); _state = 4; }
      else if (pressed(_bUP)) { delay(_tahan); waitRelease(_bUP); _state = 2; }
      if (pressed(_bOK)) { delay(_tahan); waitRelease(_bOK); setTimer(); _state = 3; }
      break;
    }

    case 4: {
      printLine(_lcd, 0, 0, "  Set SetPoint");
      printLine(_lcd, 0, 1, "  Set Schedule");
      printLine(_lcd, 0, 2, "  Set Timer");
      printLine(_lcd, 0, 3, "->" + sExit);
      if (pressed(_bDN))      { delay(_tahan); waitRelease(_bDN); _state = 1; }
      else if (pressed(_bUP)) { delay(_tahan); waitRelease(_bUP); _state = 3; }
      if (pressed(_bOK)) { delay(_tahan); waitRelease(_bOK); _state = 0; }
      break;
    }

    case 5: {
      printLine(_lcd, 0, 0, "    SET SETPOINT       ");
      printLine(_lcd, 0, 1, "->Set Suhu");
      printLine(_lcd, 0, 2, "  Set Kelembaban");
      printLine(_lcd, 0, 3, "  " + sExit);
      if (pressed(_bDN))      { delay(_tahan); waitRelease(_bDN); _state = 6; }
      else if (pressed(_bUP)) { delay(_tahan); waitRelease(_bUP); _state = 7; }
      if (pressed(_bOK)) { delay(_tahan); waitRelease(_bOK); setNilaiS(); _state = 5; }
      break;
    }

    case 6: {
      printLine(_lcd, 0, 0, "    SET SETPOINT       ");
      printLine(_lcd, 0, 1, "  Set Suhu");
      printLine(_lcd, 0, 2, "->Set Kelembaban");
      printLine(_lcd, 0, 3, "  " + sExit);
      if (pressed(_bDN))      { delay(_tahan); waitRelease(_bDN); _state = 7; }
      else if (pressed(_bUP)) { delay(_tahan); waitRelease(_bUP); _state = 5; }
      if (pressed(_bOK)) { delay(_tahan); waitRelease(_bOK); setNilaiK(); _state = 6; }
      break;
    }

    case 7: {
      printLine(_lcd, 0, 0, "    SET SETPOINT       ");
      printLine(_lcd, 0, 1, "  Set Suhu");
      printLine(_lcd, 0, 2, "  Set Kelembaban");
      printLine(_lcd, 0, 3, "->" + sExit);
      if (pressed(_bDN))      { delay(_tahan); waitRelease(_bDN); _state = 5; }
      else if (pressed(_bUP)) { delay(_tahan); waitRelease(_bUP); _state = 6; }
      if (pressed(_bOK)) { delay(_tahan); waitRelease(_bOK); _state = 0; }
      break;
    }

    case 8: {
      printLine(_lcd, 0, 0, "->Set Jadwal 1");
      printLine(_lcd, 0, 1, "  Set Jadwal 2");
      printLine(_lcd, 0, 2, "  Set Jadwal 3");
      printLine(_lcd, 0, 3, "  " + sExit);
      if (pressed(_bDN))      { delay(_tahan); waitRelease(_bDN); _state = 9; }
      else if (pressed(_bUP)) { delay(_tahan); waitRelease(_bUP); _state = 11; }
      if (pressed(_bOK)) { delay(_tahan); waitRelease(_bOK); setJadwal(1); _state = 8; }
      break;
    }

    case 9: {
      printLine(_lcd, 0, 0, "  Set Jadwal 1");
      printLine(_lcd, 0, 1, "->Set Jadwal 2");
      printLine(_lcd, 0, 2, "  Set Jadwal 3");
      printLine(_lcd, 0, 3, "  " + sExit);
      if (pressed(_bDN))      { delay(_tahan); waitRelease(_bDN); _state = 10; }
      else if (pressed(_bUP)) { delay(_tahan); waitRelease(_bUP); _state = 8; }
      if (pressed(_bOK)) { delay(_tahan); waitRelease(_bOK); setJadwal(2); _state = 9; }
      break;
    }

    case 10: {
      printLine(_lcd, 0, 0, "  Set Jadwal 1");
      printLine(_lcd, 0, 1, "  Set Jadwal 2");
      printLine(_lcd, 0, 2, "->Set Jadwal 3");
      printLine(_lcd, 0, 3, "  " + sExit);
      if (pressed(_bDN))      { delay(_tahan); waitRelease(_bDN); _state = 11; }
      else if (pressed(_bUP)) { delay(_tahan); waitRelease(_bUP); _state = 9; }
      if (pressed(_bOK)) { delay(_tahan); waitRelease(_bOK); setJadwal(3); _state = 10; }
      break;
    }

    case 11: {
      printLine(_lcd, 0, 0, "  Set Jadwal 1");
      printLine(_lcd, 0, 1, "  Set Jadwal 2");
      printLine(_lcd, 0, 2, "  Set Jadwal 3");
      printLine(_lcd, 0, 3, "->" + sExit);
      if (pressed(_bDN))      { delay(_tahan); waitRelease(_bDN); _state = 8; }
      else if (pressed(_bUP)) { delay(_tahan); waitRelease(_bUP); _state = 10; }
      if (pressed(_bOK)) { delay(_tahan); waitRelease(_bOK); _state = 0; }
      break;
    }

    default: _state = 0; break;
  }
}
