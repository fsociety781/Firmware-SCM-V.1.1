#include "MqttConfig.h"

static MqttManager* g_mgr = nullptr;

static String _lowerTrim(const String& s) {
  String r = s; r.trim();
  for (size_t i=0;i<r.length(); ++i) r.setCharAt(i, tolower(r[i]));
  return r;
}

MqttManager::MqttManager(Client &net, EEPROMConfig &eeprom)
: _mqtt(net), _eeprom(eeprom) {
  _mqtt.setCallback(&_staticOnMessage);
}

void MqttManager::begin(const char* host, uint16_t port, const char* clientId,
                        const char* username, const char* password,
                        bool retained) {
  _mqtt.setServer(host, port);
  _clientId = clientId ? clientId : String("scm-client");
  if (username && password) {
    _useAuth = true;
    _username = username;
    _password = password;
  } else {
    _useAuth = false;
  }
  _retained = retained;
  g_mgr = this;
}

bool MqttManager::ensureConnected(uint32_t retryDelayMs, uint8_t maxTries) {
  static bool wasConnected = false; // print success cuma sekali
  uint8_t tries = 0;

  while (!_mqtt.connected() && tries < maxTries) {
    Serial.printf("[MQTT] Connecting to broker... try %u/%u\n", (unsigned)(tries+1), (unsigned)maxTries);

    bool ok = _useAuth
      ? _mqtt.connect(_clientId.c_str(), _username.c_str(), _password.c_str())
      : _mqtt.connect(_clientId.c_str());

    if (ok) {
      if (!wasConnected) {
        Serial.println("[MQTT] Connected to broker!");
        wasConnected = true;
      }
      subscribeAll();
      return true;
    } else {
      Serial.printf("[MQTT] Failed, state=%d. Retrying in %lu ms...\n", _mqtt.state(), retryDelayMs);
    }

    tries++;
    delay(retryDelayMs);
  }

  if (!_mqtt.connected()) {
    Serial.println("[MQTT] Connection failed after max retries.");
    // set false supaya kalau nanti sukses lagi, akan print sekali
    wasConnected = false;
  }
  return _mqtt.connected();
}

void MqttManager::subscribeAll() {
  _mqtt.subscribe(TOPIC_SUBSCRIBE_ALL);
}

void MqttManager::loop() {
  _mqtt.loop();
}

// ===== Publish helpers =====
bool MqttManager::publishSensor(float temp, float hum, const String& timeStr) {
  JsonDocument doc;
  doc["suhu"]       = temp;
  doc["kelembaban"] = hum;
  doc["waktu"]      = timeStr; // ambil dari RTC
  return _publishJson(TOPIC_SENSOR, doc);
}

bool MqttManager::publishHistoryRecord(float temp, float hum,
                                       const String& mode,
                                       const String& timeStr,
                                       bool fanOn, bool pumpOn) {
  JsonDocument doc;
  doc["suhu"]       = temp;
  doc["kelembaban"] = hum;
  doc["mode"]       = mode;
  doc["waktu"]      = timeStr;
  doc["fan"]        = fanOn ? "ON" : "OFF";
  doc["pump"]       = pumpOn ? "ON" : "OFF";
  return _publishJson(TOPIC_HISTORY, doc);
}

bool MqttManager::publishSetPoint(const char* key, uint8_t value) {
  JsonDocument doc;
  doc[key] = value;
  return _publishJson(TOPIC_SETPOINT_ESP, doc);
}

bool MqttManager::publishTimer(uint8_t sec, uint8_t min) {
  JsonDocument doc;
  doc["Detik"] = sec;
  doc["Menit"] = min;
  return _publishJson(TOPIC_TIMER_ESP, doc);
}

bool MqttManager::publishSchedule(uint8_t idx, uint8_t hour, uint8_t minute) {
  JsonDocument doc;
  if (idx == 1) { doc["Jam1"] = hour; doc["Menit1"] = minute; return _publishJson(TOPIC_SCHEDULE1, doc); }
  if (idx == 2) { doc["Jam2"] = hour; doc["Menit2"] = minute; return _publishJson(TOPIC_SCHEDULE2, doc); }
  doc["Jam3"] = hour; doc["Menit3"] = minute; return _publishJson(TOPIC_SCHEDULE3, doc);
}

bool MqttManager::publishControlMode(uint8_t modeId) {
  JsonDocument doc;
  doc["mode"] = (int)modeId; // 1..3
  return _publishJson(TOPIC_SETPOINTM_WEB, doc);
}

bool MqttManager::publishScheduleScheme(uint8_t scheduleId) {
  // tetap kirim format string yang kamu gunakan di web: "modeScheduleX"
  JsonDocument doc;
  String s = String("modeSchedule") + String(scheduleId);
  doc["Smode"] = s;
  return _publishJson(TOPIC_SCHEDULE_MODE, doc);
}

bool MqttManager::_publishJson(const char* topic, const JsonDocument &doc) {
  char buf[256];
  size_t n = serializeJson(doc, buf, sizeof(buf));
  if (n == 0) return false;
  return _mqtt.publish(topic, buf, _retained);
}

// ===== Router =====
void MqttManager::_staticOnMessage(char* topic, byte* payload, unsigned int length) {
  if (!g_mgr) return;

  JsonDocument doc;
  {
    std::unique_ptr<char[]> tmp(new char[length + 1]);
    memcpy(tmp.get(), payload, length);
    tmp[length] = '\0';
    DeserializationError err = deserializeJson(doc, tmp.get());
    if (err) return;
  }

  g_mgr->_onMessage(topic, payload, length);

  String t = String(topic);
  if (t.equals(TOPIC_SETPOINT_WEB))        g_mgr->_handleSetPointWeb(doc);
  else if (t.equals(TOPIC_SCHEDULE_WEB)) { g_mgr->_handleSchedule(1, doc); g_mgr->_handleSchedule(2, doc); g_mgr->_handleSchedule(3, doc); }
  else if (t.equals(TOPIC_SETPOINTM_WEB))  g_mgr->_handleSetPointMW(doc);        // MODE (INT 1..3)
  else if (t.equals(TOPIC_SCHEDULE_MODE))  g_mgr->_handleScheduleMode(doc);      // SCHEDULE MODE (STRING)
  else if (t.equals(TOPIC_TIMER_WEB))      g_mgr->_handleTimerWeb(doc);
  else if (t.equals(TOPIC_CTRL_FAN))       g_mgr->_handleControlFan(doc);
  else if (t.equals(TOPIC_CTRL_PUMP))      g_mgr->_handleControlPump(doc);
}

void MqttManager::_onMessage(char* /*topic*/, byte* /*payload*/, unsigned int /*length*/) {
  // optional: debug raw message
  // Serial.printf("[MQTT] RX: %s -> %.*s\n", topic, length, (const char*)payload);
}

// ===== Helpers =====
bool MqttManager::_readOnIntOrBool(const JsonDocument& doc, const char* intKey, const char* boolKey, bool &outOn) {
  if (_hasKey(doc, intKey) && doc[intKey].is<int>())  { outOn = (doc[intKey].as<int>() != 0); return true; }
  if (_hasKey(doc, boolKey) && doc[boolKey].is<bool>()) { outOn = doc[boolKey].as<bool>(); return true; }
  return false;
}

uint8_t MqttManager::_parseScheduleId(const String& sLower) {
  // dukung "modeschedule1|2|3", "schedule1|2|3", "1|2|3"
  if (sLower.endsWith("3")) return 3;
  if (sLower.endsWith("2")) return 2;
  return 1;
}

// ===== Handlers =====
void MqttManager::_handleSetPointWeb(const JsonDocument& doc) {
  // {MinS, MidS, MinK, MidK}
  if (_hasKey(doc, "MinS") && doc["MinS"].is<int>()) {
    uint8_t v = _clamp(doc["MinS"].as<int>(), 0, 60);  _eeprom.update("MinS", v);
    if (_cb.onSetPointChanged) _cb.onSetPointChanged("MinS", v);
  }
  if (_hasKey(doc, "MidS") && doc["MidS"].is<int>()) {
    uint8_t v = _clamp(doc["MidS"].as<int>(), 0, 60);  _eeprom.update("MidS", v);
    if (_cb.onSetPointChanged) _cb.onSetPointChanged("MidS", v);
  }
  if (_hasKey(doc, "MinK") && doc["MinK"].is<int>()) {
    uint8_t v = _clamp(doc["MinK"].as<int>(), 0, 100); _eeprom.update("MinK", v);
    if (_cb.onSetPointChanged) _cb.onSetPointChanged("MinK", v);
  }
  if (_hasKey(doc, "MidK") && doc["MidK"].is<int>()) {
    uint8_t v = _clamp(doc["MidK"].as<int>(), 0, 100); _eeprom.update("MidK", v);
    if (_cb.onSetPointChanged) _cb.onSetPointChanged("MidK", v);
  }
}

void MqttManager::_handleTimerWeb(const JsonDocument& doc) {
  int sec = _eeprom.loadField("Sec");
  int min = _eeprom.loadField("Min");
  if (_hasKey(doc, "Detik") && doc["Detik"].is<int>()) sec = _clamp(doc["Detik"].as<int>(), 0, 59);
  if (_hasKey(doc, "Menit") && doc["Menit"].is<int>()) min = _clamp(doc["Menit"].as<int>(), 0, 59);
  _eeprom.update("Sec", (uint8_t)sec);
  _eeprom.update("Min", (uint8_t)min);
  if (_cb.onTimerChanged) _cb.onTimerChanged(sec, min);
}

void MqttManager::_handleSchedule(uint8_t idx, const JsonDocument& doc) {
  // { jamX/menitX } atau { JamX/MenitX }
  const char* keyH_eep = (idx==1) ? "AH1" : (idx==2) ? "AH2" : "AH3";
  const char* keyM_eep = (idx==1) ? "AM1" : (idx==2) ? "AM2" : "AM3";

  const char* kj_l = (idx==1) ? "jam1"   : (idx==2) ? "jam2"   : "jam3";
  const char* km_l = (idx==1) ? "menit1" : (idx==2) ? "menit2" : "menit3";
  const char* kj_c = (idx==1) ? "Jam1"   : (idx==2) ? "Jam2"   : "Jam3";
  const char* km_c = (idx==1) ? "Menit1" : (idx==2) ? "Menit2" : "Menit3";

  bool hasAny =
      (_hasKey(doc, kj_l) && doc[kj_l].is<int>()) ||
      (_hasKey(doc, kj_c) && doc[kj_c].is<int>()) ||
      (_hasKey(doc, km_l) && doc[km_l].is<int>()) ||
      (_hasKey(doc, km_c) && doc[km_c].is<int>());

  if (!hasAny) return;

  int H = _eeprom.loadField(keyH_eep);
  int M = _eeprom.loadField(keyM_eep);

  if (_hasKey(doc, kj_l) && doc[kj_l].is<int>()) H = _clamp(doc[kj_l].as<int>(), 0, 23);
  if (_hasKey(doc, kj_c) && doc[kj_c].is<int>()) H = _clamp(doc[kj_c].as<int>(), 0, 23);
  if (_hasKey(doc, km_l) && doc[km_l].is<int>()) M = _clamp(doc[km_l].as<int>(), 0, 59);
  if (_hasKey(doc, km_c) && doc[km_c].is<int>()) M = _clamp(doc[km_c].as<int>(), 0, 59);

  _eeprom.update(keyH_eep, (uint8_t)H);
  _eeprom.update(keyM_eep, (uint8_t)M);

  if (_cb.onScheduleChanged) _cb.onScheduleChanged(idx, (uint8_t)H, (uint8_t)M);
}

void MqttManager::_handleControlFan(const JsonDocument& doc) {
  bool fanOn;
  if (!_readOnIntOrBool(doc, "fan", "on", fanOn)) return;
  if (_cb.onControlChanged) _cb.onControlChanged(fanOn, /*pump*/false);
}

void MqttManager::_handleControlPump(const JsonDocument& doc) {
  bool pumpOn;
  if (!_readOnIntOrBool(doc, "pump", "on", pumpOn)) return;
  if (_cb.onControlChanged) _cb.onControlChanged(/*fan*/false, pumpOn);
}

void MqttManager::_handleSetPointMW(const JsonDocument& doc) {
  // MODE: int 1..3 (1=MANUAL, 2=AUTO, 3=HYBRID)
  if (!_hasKey(doc, "mode") || !doc["mode"].is<int>()) return;

  int raw = doc["mode"].as<int>();
  if (raw < 1 || raw > 3) raw = 2; // default AUTO
  uint8_t modeId = (uint8_t)raw;

  _eeprom.update("Mode", modeId);

  String modeName = (modeId==1) ? "MANUAL" : (modeId==2) ? "AUTO" : "HYBRID";
  if (_cb.onControlModeChanged) _cb.onControlModeChanged(modeId, modeName);
}

void MqttManager::_handleScheduleMode(const JsonDocument& doc) {
  // SCHEDULE MODE: string "modeSchedule1..3" (atau "schedule1", atau "1")
  String raw;
  if (_hasKey(doc, "Smode") && doc["Smode"].is<const char*>())      raw = doc["Smode"].as<const char*>();
  else if (_hasKey(doc, "mode") && doc["mode"].is<const char*>())   raw = doc["mode"].as<const char*>();
  else return;

  String sLower = _lowerTrim(raw);
  uint8_t schedId = _parseScheduleId(sLower); // 1..3
  // _eeprom.update("statusScheduleM", schedId);

  String schedName = (schedId==1) ? "SCHEDULE1" : (schedId==2) ? "SCHEDULE2" : "SCHEDULE3";
  if (_cb.onScheduleSchemeChanged) _cb.onScheduleSchemeChanged(schedId, schedName);
}