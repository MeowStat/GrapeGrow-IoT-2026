#include <unity.h>
#include "vineyard_state.h"

void setUp(void) {}
void tearDown(void) {}

// TC-VS-01..02: inclusive normal band
void test_normal_lower_bound(void) {
    TEST_ASSERT_EQUAL_STRING("NORMAL", getVineyardState(20.0f, 50.0f));
}
void test_normal_upper_bound(void) {
    TEST_ASSERT_EQUAL_STRING("NORMAL", getVineyardState(35.0f, 50.0f));
}

// TC-VS-03..04: temperature WARNING band (35 < T <= 37, RH safe)
void test_warning_temp_low_edge(void) {
    TEST_ASSERT_EQUAL_STRING("WARNING", getVineyardState(35.5f, 50.0f));
}
void test_warning_temp_high_edge(void) {
    TEST_ASSERT_EQUAL_STRING("WARNING", getVineyardState(37.0f, 50.0f));
}

// TC-VS-05: temperature CRITICAL (T > 38)
void test_critical_temp(void) {
    TEST_ASSERT_EQUAL_STRING("CRITICAL", getVineyardState(38.1f, 50.0f));
}

// TC-VS-06..07: humidity band
void test_normal_humidity_upper(void) {
    TEST_ASSERT_EQUAL_STRING("NORMAL", getVineyardState(25.0f, 75.0f));
}
void test_warning_humidity_low_edge(void) {
    TEST_ASSERT_EQUAL_STRING("WARNING", getVineyardState(25.0f, 76.0f));
}

// TC-VS-08: humidity WARNING upper edge (just below CRITICAL)
void test_warning_humidity_high_edge(void) {
    // HUMID_CRITICAL_MIN = 85, HUMID_WARNING_MAX = 85 → values < 85 stay WARNING
    TEST_ASSERT_EQUAL_STRING("WARNING", getVineyardState(25.0f, 84.9f));
}

// TC-VS-09: humidity CRITICAL
void test_critical_humidity(void) {
    TEST_ASSERT_EQUAL_STRING("CRITICAL", getVineyardState(25.0f, 85.0f));
}

// TC-VS-10: either axis triggers CRITICAL
void test_critical_both_axes(void) {
    TEST_ASSERT_EQUAL_STRING("CRITICAL", getVineyardState(39.0f, 86.0f));
}

// TC-VS-11: temperature below normal band (cold — still NORMAL state per FR spec)
void test_cold_temp_is_normal(void) {
    TEST_ASSERT_EQUAL_STRING("NORMAL", getVineyardState(19.9f, 50.0f));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_normal_lower_bound);
    RUN_TEST(test_normal_upper_bound);
    RUN_TEST(test_warning_temp_low_edge);
    RUN_TEST(test_warning_temp_high_edge);
    RUN_TEST(test_critical_temp);
    RUN_TEST(test_normal_humidity_upper);
    RUN_TEST(test_warning_humidity_low_edge);
    RUN_TEST(test_warning_humidity_high_edge);
    RUN_TEST(test_critical_humidity);
    RUN_TEST(test_critical_both_axes);
    RUN_TEST(test_cold_temp_is_normal);
    return UNITY_END();
}
