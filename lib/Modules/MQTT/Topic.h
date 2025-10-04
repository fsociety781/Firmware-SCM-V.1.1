#ifndef MQTT_TOPICS_H
#define MQTT_TOPICS_H

// Subscribe root (semua)
static constexpr const char *TOPIC_SUBSCRIBE_ALL = "raihan/#";

// Sensor & history
static constexpr const char *TOPIC_SENSOR   = "raihan/dataSensor";
static constexpr const char *TOPIC_HISTORY  = "raihan/dataHistory";

// SetPoint (ESP & Web)
static constexpr const char *TOPIC_SETPOINT_ESP  = "raihan/dataSetPoint/Esp";
static constexpr const char *TOPIC_SETPOINT_WEB  = "raihan/dataSetPoint/Web";
static constexpr const char *TOPIC_SETPOINTM_WEB = "raihan/dataSetPointM/Web"; // mode (int)

// Timer (ESP & Web)
static constexpr const char *TOPIC_TIMER_ESP = "raihan/dataSetPoint/Esp/Timer";
static constexpr const char *TOPIC_TIMER_WEB = "raihan/dataSetPoint/Web/Timer";

// Control
static constexpr const char *TOPIC_CTRL_FAN  = "raihan/Controll/fan";
static constexpr const char *TOPIC_CTRL_PUMP = "raihan/Controll/pump";

// Schedule mode & schedules
static constexpr const char *TOPIC_SCHEDULE_MODE = "raihan/dataSetPoint/ScheduleMode";
static constexpr const char *TOPIC_SCHEDULE1     = "raihan/dataSetSchedule1";
static constexpr const char *TOPIC_SCHEDULE2     = "raihan/dataSetSchedule2";
static constexpr const char *TOPIC_SCHEDULE3     = "raihan/dataSetSchedule3";
static constexpr const char *TOPIC_SCHEDULE_WEB  = "raihan/dataSetSchedule/Web"; // format jam1/menit1 dst

#endif


