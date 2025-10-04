#include "EEPROM_Config.h"
#include <Arduino.h>

namespace EEPAddr {
    constexpr int MinS   = 0;
    constexpr int MidS   = 1;
    constexpr int MinK   = 3;
    constexpr int MidK   = 4;
    constexpr int AH1    = 5;
    constexpr int AM1    = 6;
    constexpr int AH2    = 7;
    constexpr int AM2    = 8;
    constexpr int Min    = 9;
    constexpr int Sec    = 10;
    constexpr int AH3    = 11;
    constexpr int AM3    = 12;
    constexpr int Mode   = 13;
    constexpr int Smode  = 14;
    constexpr int Smodelength = 16; // max 16 byte string, bisa diubah sesuai kebutuhan
}

EEPROMConfig::EEPROMConfig() {}

void EEPROMConfig::begin() {
    EEPROM.begin(64); // Naikkan jika address makin banyak
    loadAll();
}

void EEPROMConfig::reload() {
    loadAll();
}

void EEPROMConfig::loadAll() {
    setPoints.MinS   = EEPROM.read(EEPAddr::MinS);
    setPoints.MidS   = EEPROM.read(EEPAddr::MidS);
    setPoints.MinK   = EEPROM.read(EEPAddr::MinK);
    setPoints.MidK   = EEPROM.read(EEPAddr::MidK);
    schedule1.AH1    = EEPROM.read(EEPAddr::AH1);
    schedule1.AM1    = EEPROM.read(EEPAddr::AM1);
    schedule1.AH2    = EEPROM.read(EEPAddr::AH2);
    schedule1.AM2    = EEPROM.read(EEPAddr::AM2);
    schedule1.AH3    = EEPROM.read(EEPAddr::AH3);
    schedule1.AM3    = EEPROM.read(EEPAddr::AM3);
    timer1.Min       = EEPROM.read(EEPAddr::Min);
    timer1.Sec       = EEPROM.read(EEPAddr::Sec);

    modeStruct.statusModeW = EEPROM.read(EEPAddr::Mode);

    // load string dari EEPROM
    char buf[EEPAddr::Smodelength + 1];
    for (int i = 0; i < EEPAddr::Smodelength; ++i)
        buf[i] = EEPROM.read(EEPAddr::Smode + i);
    buf[EEPAddr::Smodelength] = '\0';
    modeStruct.statusScheduleM = String(buf);
}

void EEPROMConfig::update(const char* field, uint8_t value) {
    if      (!strcmp(field, "MinS"))   { setPoints.MinS = value;   EEPROM.write(EEPAddr::MinS, value); }
    else if (!strcmp(field, "MidS"))   { setPoints.MidS = value;   EEPROM.write(EEPAddr::MidS, value); }
    else if (!strcmp(field, "MinK"))   { setPoints.MinK = value;   EEPROM.write(EEPAddr::MinK, value); }
    else if (!strcmp(field, "MidK"))   { setPoints.MidK = value;   EEPROM.write(EEPAddr::MidK, value); }
    else if (!strcmp(field, "AH1"))    { schedule1.AH1 = value;    EEPROM.write(EEPAddr::AH1, value); }
    else if (!strcmp(field, "AM1"))    { schedule1.AM1 = value;    EEPROM.write(EEPAddr::AM1, value); }
    else if (!strcmp(field, "AH2"))    { schedule1.AH2 = value;    EEPROM.write(EEPAddr::AH2, value); }
    else if (!strcmp(field, "AM2"))    { schedule1.AM2 = value;    EEPROM.write(EEPAddr::AM2, value); }
    else if (!strcmp(field, "AH3"))    { schedule1.AH3 = value;    EEPROM.write(EEPAddr::AH3, value); }
    else if (!strcmp(field, "AM3"))    { schedule1.AM3 = value;    EEPROM.write(EEPAddr::AM3, value); }
    else if (!strcmp(field, "Min"))    { timer1.Min    = value;    EEPROM.write(EEPAddr::Min, value); }
    else if (!strcmp(field, "Sec"))    { timer1.Sec    = value;    EEPROM.write(EEPAddr::Sec, value); }
    else if (!strcmp(field, "Mode")) { modeStruct.statusModeW = value; EEPROM.write(EEPAddr::Mode, value);}
    else {
        Serial.println("Unknown field!");
        return;
    }
    EEPROM.commit();
    Serial.print("Updated "); Serial.print(field); Serial.print(" to: "); Serial.println(value);
}

// Untuk update string ke EEPROM (dengan max length yang sudah ditentukan)
void EEPROMConfig::update(const char* field, const String& value) {
    if (!strcmp(field, "statusScheduleM")) {
        modeStruct.statusScheduleM = value;
        for (int i = 0; i < EEPAddr::Smodelength; ++i) {
            char c = i < value.length() ? value[i] : 0;
            EEPROM.write(EEPAddr::Smode + i, c);
        }
        EEPROM.commit();
        Serial.print("Updated statusScheduleM to: "); Serial.println(value);
    }
}

// Untuk baca string dari EEPROM (opsional)
String EEPROMConfig::loadStringField(const char* field) {
    if (!strcmp(field, "statusScheduleM")) {
        char buf[EEPAddr::Smodelength + 1];
        for (int i = 0; i < EEPAddr::Smodelength; ++i)
            buf[i] = EEPROM.read(EEPAddr::Smode + i);
        buf[EEPAddr::Smodelength] = '\0';
        modeStruct.statusScheduleM = String(buf);
        return modeStruct.statusScheduleM;
    }
    return String();
}

uint8_t EEPROMConfig::loadField(const char* field) {
    uint8_t val = 0;
    if      (!strcmp(field, "MinS"))   val = setPoints.MinS  = EEPROM.read(EEPAddr::MinS);
    else if (!strcmp(field, "MidS"))   val = setPoints.MidS  = EEPROM.read(EEPAddr::MidS);
    else if (!strcmp(field, "MinK"))   val = setPoints.MinK  = EEPROM.read(EEPAddr::MinK);
    else if (!strcmp(field, "MidK"))   val = setPoints.MidK  = EEPROM.read(EEPAddr::MidK);
    else if (!strcmp(field, "AH1"))    val = schedule1.AH1   = EEPROM.read(EEPAddr::AH1);
    else if (!strcmp(field, "AM1"))    val = schedule1.AM1   = EEPROM.read(EEPAddr::AM1);
    else if (!strcmp(field, "AH2"))    val = schedule1.AH2   = EEPROM.read(EEPAddr::AH2);
    else if (!strcmp(field, "AM2"))    val = schedule1.AM2   = EEPROM.read(EEPAddr::AM2);
    else if (!strcmp(field, "AH3"))    val = schedule1.AH3   = EEPROM.read(EEPAddr::AH3);
    else if (!strcmp(field, "AM3"))    val = schedule1.AM3   = EEPROM.read(EEPAddr::AM3);
    else if (!strcmp(field, "Min"))    val = timer1.Min      = EEPROM.read(EEPAddr::Min);
    else if (!strcmp(field, "Sec"))    val = timer1.Sec      = EEPROM.read(EEPAddr::Sec);
    else if (!strcmp(field, "Mode"))   val = modeStruct.statusModeW = EEPROM.read(EEPAddr::Mode);
    else {
        Serial.println("Unknown field!");
        return 0;                                                               
    }
    return val;
}
