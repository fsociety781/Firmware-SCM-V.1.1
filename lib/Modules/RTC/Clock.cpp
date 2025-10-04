#include "Clock.h"

MyRTC::MyRTC() : _rtc(), _now() {}

void MyRTC::begin() {
    _rtc.begin();
    if (_rtc.lostPower()) {
        // Set default waktu ke compile time (bisa diganti sesuai kebutuhan)
        _rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
      _rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
}

DateTime MyRTC::now() {
    _now = _rtc.now();
    return _now;
}

String MyRTC::getTimeStr() const {
    char buf[9];
    snprintf(buf, sizeof(buf), "%02d:%02d:%02d", _now.hour(), _now.minute(), _now.second());
    return String(buf);
}

String MyRTC::getDateStr() const {
    char buf[11];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d", _now.year(), _now.month(), _now.day());
    return String(buf);
}
