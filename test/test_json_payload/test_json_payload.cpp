#include <unity.h>
#include "telemetry_json.h"
#include "vineyard_state.h"
#include <string.h>
#include <stdio.h>

void setUp(void) {}
void tearDown(void) {}

// Fixed inputs for deterministic assertions
static const float T_NORMAL   = 27.20f;
static const float H_NORMAL   = 62.40f;
static const float T_CRITICAL = 39.50f;
static const float H_CRITICAL = 88.00f;

// TC-JP-01: all 7 required field names are present
void test_all_seven_fields_present(void) {
    char buf[256];
    buildMqttPayload(buf, sizeof(buf),
        T_NORMAL, H_NORMAL, "NORMAL",
        true, false, "Normal", 0.920f);
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"temperature\""));
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"humidity\""));
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"vineyard_state\""));
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"pump_status\""));
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"fan_status\""));
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"anomaly_label\""));
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"anomaly_score\""));
}

// TC-JP-02: no extra top-level keys (count the ": occurrences)
void test_exactly_seven_fields(void) {
    char buf[256];
    buildMqttPayload(buf, sizeof(buf),
        T_NORMAL, H_NORMAL, "NORMAL",
        true, false, "Normal", 0.920f);
    int count = 0;
    const char* p = buf;
    while ((p = strstr(p, "\":")) != NULL) { count++; p += 2; }
    TEST_ASSERT_EQUAL_INT(7, count);
}

// TC-JP-03: vineyard_state is a quoted string
void test_vineyard_state_is_string(void) {
    char buf[256];
    buildMqttPayload(buf, sizeof(buf),
        T_NORMAL, H_NORMAL, "NORMAL",
        true, false, "Normal", 0.920f);
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"vineyard_state\":\"NORMAL\""));
}

// TC-JP-04: pump_status / fan_status are "ON"/"OFF" strings (not booleans)
void test_pump_fan_are_on_off_strings(void) {
    char buf[256];
    buildMqttPayload(buf, sizeof(buf),
        T_NORMAL, H_NORMAL, "NORMAL",
        true, false, "Normal", 0.920f);
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"pump_status\":\"ON\""));
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"fan_status\":\"OFF\""));
}

void test_pump_off_fan_on(void) {
    char buf[256];
    buildMqttPayload(buf, sizeof(buf),
        T_CRITICAL, H_CRITICAL, "CRITICAL",
        false, true, "Heat Stress", 0.810f);
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"pump_status\":\"OFF\""));
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"fan_status\":\"ON\""));
}

// TC-JP-05: anomaly_score is a number (no surrounding quotes)
void test_anomaly_score_is_number(void) {
    char buf[256];
    buildMqttPayload(buf, sizeof(buf),
        T_NORMAL, H_NORMAL, "NORMAL",
        true, false, "Normal", 0.920f);
    // Should contain  "anomaly_score":0.920  (no quotes around the value)
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"anomaly_score\":0.920"));
    TEST_ASSERT_NULL(strstr(buf, "\"anomaly_score\":\""));  // NOT a string
}

// TC-JP-06: snapshot NORMAL — exact golden string
void test_snapshot_normal(void) {
    char buf[256];
    buildMqttPayload(buf, sizeof(buf),
        T_NORMAL, H_NORMAL,
        getVineyardState(T_NORMAL, H_NORMAL),
        true, false, "Normal", 0.920f);
    const char* expected =
        "{\"temperature\":27.20,\"humidity\":62.40,"
        "\"vineyard_state\":\"NORMAL\","
        "\"pump_status\":\"ON\",\"fan_status\":\"OFF\","
        "\"anomaly_label\":\"Normal\",\"anomaly_score\":0.920}";
    TEST_ASSERT_EQUAL_STRING(expected, buf);
}

// TC-JP-07: snapshot CRITICAL — exact golden string
void test_snapshot_critical(void) {
    char buf[256];
    buildMqttPayload(buf, sizeof(buf),
        T_CRITICAL, H_CRITICAL,
        getVineyardState(T_CRITICAL, H_CRITICAL),
        true, true, "Heat Stress", 0.810f);
    const char* expected =
        "{\"temperature\":39.50,\"humidity\":88.00,"
        "\"vineyard_state\":\"CRITICAL\","
        "\"pump_status\":\"ON\",\"fan_status\":\"ON\","
        "\"anomaly_label\":\"Heat Stress\",\"anomaly_score\":0.810}";
    TEST_ASSERT_EQUAL_STRING(expected, buf);
}

// Write golden fixture file consumed by Phase 03 replay script.
static void write_golden_json(void) {
    char normal_buf[256], critical_buf[256];
    buildMqttPayload(normal_buf, sizeof(normal_buf),
        T_NORMAL, H_NORMAL,
        getVineyardState(T_NORMAL, H_NORMAL),
        true, false, "Normal", 0.920f);
    buildMqttPayload(critical_buf, sizeof(critical_buf),
        T_CRITICAL, H_CRITICAL,
        getVineyardState(T_CRITICAL, H_CRITICAL),
        true, true, "Heat Stress", 0.810f);

    // Ensure directory exists
#ifdef _WIN32
    system("if not exist test\\golden mkdir test\\golden");
#else
    system("mkdir -p test/golden");
#endif

    // Write each record as a plain-text file (raw MQTT payload, no extra escaping).
    // replay_telemetry.py reads these verbatim as the MQTT message body.
    const char* files[]    = {"test/golden/normal.json",   "test/golden/critical.json"};
    const char* payloads[] = {normal_buf, critical_buf};
    for (int i = 0; i < 2; i++) {
        FILE* f = fopen(files[i], "w");
        if (f) { fprintf(f, "%s\n", payloads[i]); fclose(f); printf("[golden] %s\n", files[i]); }
        else   { printf("[golden] WARNING: could not open %s\n", files[i]); }
    }
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_all_seven_fields_present);
    RUN_TEST(test_exactly_seven_fields);
    RUN_TEST(test_vineyard_state_is_string);
    RUN_TEST(test_pump_fan_are_on_off_strings);
    RUN_TEST(test_pump_off_fan_on);
    RUN_TEST(test_anomaly_score_is_number);
    RUN_TEST(test_snapshot_normal);
    RUN_TEST(test_snapshot_critical);
    int result = UNITY_END();

    // Always write golden fixture, regardless of test pass/fail
    write_golden_json();
    return result;
}
