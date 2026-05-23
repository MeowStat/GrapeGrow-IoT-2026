#include <unity.h>
#include "auto_mode.h"

void setUp(void) {}
void tearDown(void) {}

// TC-AH-01: RH below ON threshold, pump was OFF → turns ON
void test_pump_turns_on_below_threshold(void) {
    AutoDecision d = applyAutoHysteresis(39.0f, false, false);
    TEST_ASSERT_TRUE(d.pump);
}

// TC-AH-02: RH exactly at ON threshold (40.0), pump was OFF → stays OFF (not < 40)
void test_pump_stays_off_at_on_threshold(void) {
    AutoDecision d = applyAutoHysteresis(40.0f, false, false);
    TEST_ASSERT_FALSE(d.pump);
}

// TC-AH-03: RH between ON and OFF thresholds, pump was ON → holds ON (no chatter)
void test_pump_holds_on_between_thresholds(void) {
    AutoDecision d = applyAutoHysteresis(42.0f, true, false);
    TEST_ASSERT_TRUE(d.pump);
}

// TC-AH-04: RH at OFF threshold (45.0), pump was ON → turns OFF
void test_pump_turns_off_at_off_threshold(void) {
    AutoDecision d = applyAutoHysteresis(45.0f, true, false);
    TEST_ASSERT_FALSE(d.pump);
}

// TC-AH-05: RH above OFF threshold, pump was OFF → stays OFF
void test_pump_stays_off_above_off_threshold(void) {
    AutoDecision d = applyAutoHysteresis(46.0f, false, false);
    TEST_ASSERT_FALSE(d.pump);
}

// TC-AH-06: RH exactly at fan ON threshold (80.0), fan was OFF → stays OFF (not > 80)
void test_fan_stays_off_at_on_threshold(void) {
    AutoDecision d = applyAutoHysteresis(80.0f, false, false);
    TEST_ASSERT_FALSE(d.fan);
}

// TC-AH-07: RH above fan ON threshold, fan was OFF → turns ON
void test_fan_turns_on_above_threshold(void) {
    AutoDecision d = applyAutoHysteresis(81.0f, false, false);
    TEST_ASSERT_TRUE(d.fan);
}

// TC-AH-08: RH between fan thresholds, fan was ON → holds ON (no chatter)
void test_fan_holds_on_between_thresholds(void) {
    AutoDecision d = applyAutoHysteresis(76.0f, false, true);
    TEST_ASSERT_TRUE(d.fan);
}

// TC-AH-09: RH at fan OFF threshold (75.0), fan was ON → turns OFF
void test_fan_turns_off_at_off_threshold(void) {
    AutoDecision d = applyAutoHysteresis(75.0f, false, true);
    TEST_ASSERT_FALSE(d.fan);
}

// TC-AH-10: No-chatter sweep — RH 35→50→35 pumps through states correctly
void test_no_chatter_sweep(void) {
    // Step 1: RH=35, pump was OFF → turns ON
    AutoDecision s1 = applyAutoHysteresis(35.0f, false, false);
    TEST_ASSERT_TRUE(s1.pump);  // ON
    // Step 2: RH=50, pump was ON (from s1) → turns OFF (>=45)
    AutoDecision s2 = applyAutoHysteresis(50.0f, s1.pump, false);
    TEST_ASSERT_FALSE(s2.pump); // OFF
    // Step 3: RH=35 again, pump was OFF → turns ON again
    AutoDecision s3 = applyAutoHysteresis(35.0f, s2.pump, false);
    TEST_ASSERT_TRUE(s3.pump);  // ON — sequence: ON, OFF, ON (not ON, OFF, ON wrongly)
}

// TC-AH-11: pump and fan are independent
void test_pump_fan_independent(void) {
    // High humidity: pump OFF (above range), fan ON
    AutoDecision d = applyAutoHysteresis(82.0f, false, false);
    TEST_ASSERT_FALSE(d.pump);
    TEST_ASSERT_TRUE(d.fan);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_pump_turns_on_below_threshold);
    RUN_TEST(test_pump_stays_off_at_on_threshold);
    RUN_TEST(test_pump_holds_on_between_thresholds);
    RUN_TEST(test_pump_turns_off_at_off_threshold);
    RUN_TEST(test_pump_stays_off_above_off_threshold);
    RUN_TEST(test_fan_stays_off_at_on_threshold);
    RUN_TEST(test_fan_turns_on_above_threshold);
    RUN_TEST(test_fan_holds_on_between_thresholds);
    RUN_TEST(test_fan_turns_off_at_off_threshold);
    RUN_TEST(test_no_chatter_sweep);
    RUN_TEST(test_pump_fan_independent);
    return UNITY_END();
}
