#ifndef MQTT_CONFIG_MANAGER_H
#define MQTT_CONFIG_MANAGER_H

#include <Arduino.h>
#include <WiFiClient.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "EEPROM_Config.h"
#include "Topic.h"

struct MqttAppCallbacks {
  std::function<void(const char* key, uint8_t val)>           onSetPointChanged;       // "MinS","MidS","MinK","MidK"
  std::function<void(uint8_t sec, uint8_t min)>               onTimerChanged;          // Detik, Menit
  std::function<void(uint8_t idx, uint8_t h, uint8_t m)>      onScheduleChanged;       // idx=1..3
  std::function<void(bool fanOn, bool pumpOn)>                onControlChanged;        // Fan/Pump

  // BENAR-BENAR TERPISAH:
  std::function<void(uint8_t modeId, const String& modeName)> onControlModeChanged;     // MODE: 1..3
  std::function<void(uint8_t scheduleId, const String& name)> onScheduleSchemeChanged;  // SCHEDULE MODE: 1..3
};

class MqttManager {
public:
  explicit MqttManager(Client &net, EEPROMConfig &eeprom);

  void begin(const char* host, uint16_t port, const char* clientId,
             const char* username = nullptr, const char* password = nullptr,
             bool retained = true);

  bool ensureConnected(uint32_t retryDelayMs = 1000, uint8_t maxTries = 5);
  void subscribeAll();
  void loop();

  void setCallbacks(const MqttAppCallbacks& cb) { _cb = cb; }

  // ===== Publish helpers =====
  bool publishSensor(float temp, float hum, const String& timeStr);
  bool publishHistoryRecord(float temp, float hum, const String& mode,
                            const String& timeStr, bool fanOn, bool pumpOn);
  bool publishSetPoint(const char* key, uint8_t value);             // -> TOPIC_SETPOINT_ESP
  bool publishTimer(uint8_t sec, uint8_t min);                      // -> TOPIC_TIMER_ESP
  bool publishSchedule(uint8_t idx, uint8_t hour, uint8_t minute);  // -> SCHEDULE1..3

  // Optional: kirim balik saat device mengubah MODE/SCHEDULE MODE
  bool publishControlMode(uint8_t modeId);
  bool publishScheduleScheme(uint8_t scheduleId);

  PubSubClient& client() { return _mqtt; }
  void setRetained(bool r) { _retained = r; }

private:
  // router
  static void _staticOnMessage(char* topic, byte* payload, unsigned int length);
  void _onMessage(char* topic, byte* payload, unsigned int length);
  bool _publishJson(const char* topic, const JsonDocument &doc);

  // handlers
  void _handleSetPointWeb(const JsonDocument& doc);
  void _handleTimerWeb(const JsonDocument& doc);
  void _handleSchedule(uint8_t idx, const JsonDocument& doc);
  void _handleControlFan(const JsonDocument& doc);
  void _handleControlPump(const JsonDocument& doc);

  // TERPISAH:
  void _handleSetPointMW(const JsonDocument& doc);   // MODE: int 1..3
  void _handleScheduleMode(const JsonDocument& doc); // SCHEDULE MODE: "modeSchedule1..3"

  // helpers
  uint8_t _clamp(uint8_t v, uint8_t lo, uint8_t hi) const {
    return (v < lo) ? lo : (v > hi) ? hi : v;
  }
  static bool _hasKey(const JsonDocument& doc, const char* key) {
    return !doc[key].isNull();
  }
  static bool _readOnIntOrBool(const JsonDocument& doc, const char* intKey, const char* boolKey, bool &outOn);

  static uint8_t _parseScheduleId(const String& sLower); // 1..3 dari "modescheduleX"/"scheduleX"/"X"

private:
  PubSubClient _mqtt;
  EEPROMConfig &_eeprom;
  MqttAppCallbacks _cb;

  String _clientId, _username, _password;
  bool   _useAuth = false;
  bool   _retained = true;
};

#endif
