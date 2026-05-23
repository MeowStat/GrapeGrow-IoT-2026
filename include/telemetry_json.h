#pragma once
#include <stdio.h>

/** Fills buf with the 7-field local MQTT telemetry JSON sent to TinyGateway.
 *  pump/fan serialized as "ON"/"OFF"; anomaly_score at 3-decimal precision. */
inline void buildMqttPayload(char* buf, size_t bufSize,
    float temp, float humi, const char* state,
    bool pump, bool fan,
    const char* anomalyLabel, float anomalyScore)
{
    snprintf(buf, bufSize,
        "{\"temperature\":%.2f,\"humidity\":%.2f,"
        "\"vineyard_state\":\"%s\","
        "\"pump_status\":\"%s\",\"fan_status\":\"%s\","
        "\"anomaly_label\":\"%s\",\"anomaly_score\":%.3f}",
        temp, humi, state,
        pump ? "ON" : "OFF", fan ? "ON" : "OFF",
        anomalyLabel, anomalyScore);
}
