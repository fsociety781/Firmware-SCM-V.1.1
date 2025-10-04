#ifndef PROVISIONING_H
#define PROVISIONING_H

#include <Arduino.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <WebServer.h>
#include "LedTask/LedTask.h"

class Provisioning {
public:
        Provisioning(
        const char* ap_ssid,
        const char* ap_pass,
        LedTask& ledTask,
        const char* file_path = "/device_info.json"
    );

    void begin();
    bool isProvisioned();
    String getIdentity();
private:
    void startAPMode();
    void setupWebServer();
    static void handleUpload();
    static void handleRoot();
    static void handleSuccess();
    String _ap_ssid;
    String _ap_pass;
    String _file_path;
    static WebServer* _server;
    LedTask& _ledTask;
    static LedTask* _staticLedTask;
};

#endif
