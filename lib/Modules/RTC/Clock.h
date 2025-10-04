#ifndef MYRTC_H
#define MYRTC_H

#include <RTClib.h>

class MyRTC {
public:
    MyRTC();
    void begin();
    DateTime now();
    String getTimeStr() const;
    String getDateStr() const;

private:
    RTC_DS3231 _rtc;
    DateTime _now;
};

#endif
