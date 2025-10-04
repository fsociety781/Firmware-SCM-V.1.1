#ifndef EEPROMCONFIG_H
#define EEPROMCONFIG_H

#include <Arduino.h>
#include <EEPROM.h>

struct SetPoints  { uint8_t MinS, MidS, MinK, MidK; };
struct Schedule1  { uint8_t AH1, AM1, AH2, AM2, AH3, AM3; };
struct timers     { uint8_t Min, Sec; };
struct MoDe       { uint8_t statusModeW; String statusScheduleM; }; 

class EEPROMConfig {
public:
    SetPoints setPoints;
    Schedule1 schedule1;
    timers timer1;
    MoDe modeStruct; 

    uint8_t mode, smode;

    EEPROMConfig();

    void begin();
    void reload(); 
    void update(const char* field, uint8_t value);
    uint8_t loadField(const char* field);
    void update(const char* field, const String& value);  // Untuk string
    String loadStringField(const char* field);

private:
    void loadAll();
};

#endif
