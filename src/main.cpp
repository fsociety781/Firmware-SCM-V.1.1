#include <Arduino.h>

// ===== Tasks & Modules =====
#include <dhtTask/dhtTask.h>
#include <ClockTask/ClockTask.h>
#include <LedTask/LedTask.h>
#include <PROVISIONING/provisioning.h>
#include "EEPROM_Config.h"
#include <WifiManagerTask/WifiManagerTask.h>
#include <DISPLAY/Display.h>

#include <MENU/MenuConfig.h>
#include <MenuTask/MenuTask.h>

// ===== MQTT =====
#include <MQTT/MqttConfig.h>
#include <MQTT/Topic.h>
#include <WiFiClient.h>

// =================== Konfigurasi PIN ===================
#define DHTPIN   15
#define DHTTYPE  DHT22
#define LED_PIN  4

#define B_UP     12
#define B_DN     13
#define B_OK     14

// =================== Konfigurasi MQTT ===================
static const char* MQTT_HOST = "broker.emqx.io";  // <-- ubah sesuai broker
static const uint16_t MQTT_PORT = 1883;
static const char* MQTT_CLIENT_ID = "SCM-ESP32";
static const char* MQTT_USER = nullptr;         // set jika butuh auth
static const char* MQTT_PASS = nullptr;

// =================== Objek Modul ===================
MyDHT myDht(DHTPIN, DHTTYPE);
DHTTask dhtTask(myDht);

MyRTC myRtc;
RTCTask rtcTask(myRtc);

LedIndicator led(LED_PIN);
LedTask ledTask(led);

Provisioning provision("SCM-PROVISIONING", "password", ledTask);

EEPROMConfig eepromConfig;

WifiManagerTask wifiManagerTask(ledTask);

LcdDisplay lcd(0x27, 20, 4);     // 20x4 I2C LCD

// =================== Menu ===================
MenuEngine menuEngine(lcd, dhtTask, rtcTask, eepromConfig);
MenuTask   menuTask(menuEngine, /*periodMs*/20, /*prio*/1, /*stackWords*/4096, /*core*/1);

// =================== MQTT ===================
WiFiClient   wifiClient;
MqttManager  mqttMgr(wifiClient, eepromConfig);

// =================== Task Kirim Data ===================
static TaskHandle_t s_sendTaskHandle = nullptr;

// helper: ambil nama MODE kontrol dari EEPROM id (1..3)
static String modeNameFromId(uint8_t id) {
  switch (id) {
    case 1: return "MANUAL";
    case 2: return "AUTO";
    case 3: return "HYBRID";
  }
}

// helper: format waktu untuk history (YYYY/MM/DD HH:MM:SS)
static String makeTimeStamp(const DateTime& dt) {
  char waktu[32];
  snprintf(waktu, sizeof(waktu), "%04d/%02d/%02d %02d:%02d:%02d",
           dt.year(), dt.month(), dt.day(), dt.hour(), dt.minute(), dt.second());
  return String(waktu);
}

static void sendDataTask(void* parameter) {
  (void)parameter;

  for (;;) {
    // Pastikan MQTT connect sebelum publish
    mqttMgr.ensureConnected(1000, 3);

    // Ambil data sensor
    float t = dhtTask.getTemperature();
    float h = dhtTask.getHumidity();
    bool  valid = dhtTask.isValid();

    // Ambil waktu
    DateTime now = rtcTask.getNow();
    String   timeStr = makeTimeStamp(now);

    // Ambil mode kontrol dari EEPROM (1..3) -> nama
    uint8_t modeId = eepromConfig.loadField("CtrlMode");
    if (modeId < 1 || modeId > 3) modeId = 2;
    String modeName = modeNameFromId(modeId);

    // (opsional) status aktuator—kalau kamu punya variabel statusFan/statusPump global,
    // gantikan dua baris di bawah ini sesuai projekmu
    bool statusFan = false;
    bool statusPump = false;

    // Publish sensor & history
    if (valid) {
      mqttMgr.publishSensor(t, h, timeStr);
      mqttMgr.publishHistoryRecord(t, h, modeName, timeStr, statusFan, statusPump);
    }

    vTaskDelay(pdMS_TO_TICKS(5000)); // setiap 5 detik
  }
}

// =================== Setup ===================
void setup() {
  Serial.begin(9600);
  delay(50);
  Serial.println();
  Serial.println("==== Booting SCM Firmware ====");

  // LED task (indikator)
  ledTask.startTask();

  // Provisioning (AP untuk provisioning awal jika perlu)
  provision.begin();

  // WiFi manager (SSID/Pass contoh)
  wifiManagerTask.begin("COBOX_SCM", "password");

  // EEPROM config
  eepromConfig.begin();

  // Sensor & RTC tasks
  dhtTask.startTask();
  myRtc.begin();            // pastikan MyRTC punya begin()
  rtcTask.startTask();      // jalankan task RTC (update periodik)

  // LCD
  lcd.begin();

  // Menu: set tombol, debounce, mode awal
  menuEngine.setButton(B_UP, B_DN, B_OK);
  menuEngine.setDelay(200);

  // Status bar awal = MODE kontrol dari EEPROM
  {
    uint8_t savedMode = eepromConfig.loadField("Mode");
    if (savedMode < 1 || savedMode > 3) savedMode = 2;
    String modeName = modeNameFromId(savedMode);
    menuEngine.setStatusMode(savedMode);  // "MANUAL"/"AUTO"/"HYBRID"
  }

  // Jalankan task menu (UI)
  menuTask.start();

  // MQTT begin
  mqttMgr.begin(MQTT_HOST, MQTT_PORT, MQTT_CLIENT_ID, MQTT_USER, MQTT_PASS, /*retained*/true);

  // Set callbacks MQTT (update EEPROM/UI saat ada pesan masuk)
  MqttAppCallbacks cbs;

  cbs.onSetPointChanged = [](const char* key, uint8_t val){
    Serial.printf("[MQTT] SetPoint changed: %s = %u\n", key, val);
  };

  cbs.onTimerChanged = [](uint8_t sec, uint8_t min){
    Serial.printf("[MQTT] Timer changed: %02u:%02u\n", min, sec);
  };

  cbs.onScheduleChanged = [](uint8_t idx, uint8_t h, uint8_t m){
    Serial.printf("[MQTT] Schedule #%u changed: %02u:%02u\n", idx, h, m);
  };

  cbs.onControlChanged = [](bool fanOn, bool pumpOn){
    // NOTE: di projek aslimu kamu bisa kontrol pin di sini.
    if (fanOn)  Serial.println("[MQTT] FAN -> ON");
    if (pumpOn) Serial.println("[MQTT] PUMP -> ON");
    // jika false menandakan parameter tidak berubah, abaikan saja.
  };

  // MODE (int 1..3)
cbs.onControlModeChanged = [&](uint8_t modeId, const String& modeName){
  Serial.printf("[MQTT] CONTROL MODE: %u (%s)\n", modeId, modeName.c_str());
  menuEngine.setStatusMode(modeId);   // biar pasti cocok dengan implementasi
};
  // SCHEDULE MODE (string modeScheduleX)
  cbs.onScheduleSchemeChanged = [&](uint8_t scheduleId, const String& scheduleName){
    Serial.printf("[MQTT] SCHEDULE SCHEME: %u (%s)\n", scheduleId, scheduleName.c_str());
    // Kalau ingin tampilkan juga di UI, bisa buat baris terpisah atau icon.
  };

  mqttMgr.setCallbacks(cbs);

  // Coba connect ke broker sekali di awal
  mqttMgr.ensureConnected(1000, 5);

  // Task kirim data periodik
  xTaskCreatePinnedToCore(
    sendDataTask, "SendDataTask",
    4096, nullptr,
    1, &s_sendTaskHandle,
    1  // core 1
  );

  Serial.println("[INIT] System ready.");
}

// =================== Loop ===================
void loop() {
  // Jaga koneksi MQTT & proses incoming messages
  if (!mqttMgr.client().connected()) {
    mqttMgr.ensureConnected(1000, 3);
  }
  mqttMgr.loop();

  vTaskDelay(pdMS_TO_TICKS(250));
}
