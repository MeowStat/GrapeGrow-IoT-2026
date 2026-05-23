#include <unity.h>
#include "ml_postprocess.h"
#include <string.h>

void setUp(void) {}
void tearDown(void) {}

static const float THRESHOLD = 0.5f;

// TC-ML-01: single output, score above threshold → Anomaly
void test_single_output_anomaly(void) {
    float scores[] = {0.85f};
    MLResult_t r = decideLabel(scores, 1, THRESHOLD);
    TEST_ASSERT_EQUAL_STRING("Anomaly", r.label);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.85f, r.confidence);
}

// TC-ML-02: single output, score below threshold → Normal
void test_single_output_normal(void) {
    float scores[] = {0.30f};
    MLResult_t r = decideLabel(scores, 1, THRESHOLD);
    TEST_ASSERT_EQUAL_STRING("Normal", r.label);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.30f, r.confidence);
}

// TC-ML-03: single output, score exactly at threshold → Anomaly (>= threshold? No: score > threshold)
void test_single_output_at_threshold(void) {
    // decideLabel uses score > anomalyThreshold, so 0.5 == 0.5 → NOT anomaly
    float scores[] = {0.5f};
    MLResult_t r = decideLabel(scores, 1, THRESHOLD);
    TEST_ASSERT_EQUAL_STRING("Normal", r.label);
}

// TC-ML-04: multi-output, argmax=0 → Normal
void test_multi_argmax_normal(void) {
    float scores[] = {0.9f, 0.1f, 0.0f, 0.0f};
    MLResult_t r = decideLabel(scores, 4, THRESHOLD);
    TEST_ASSERT_EQUAL_STRING("Normal", r.label);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.9f, r.confidence);
}

// TC-ML-05: multi-output, argmax=1 → Disease Risk
void test_multi_argmax_disease_risk(void) {
    float scores[] = {0.1f, 0.7f, 0.1f, 0.1f};
    MLResult_t r = decideLabel(scores, 4, THRESHOLD);
    TEST_ASSERT_EQUAL_STRING("Disease Risk", r.label);
}

// TC-ML-06: multi-output, argmax=2 → Heat Stress
void test_multi_argmax_heat_stress(void) {
    float scores[] = {0.0f, 0.1f, 0.8f, 0.1f};
    MLResult_t r = decideLabel(scores, 4, THRESHOLD);
    TEST_ASSERT_EQUAL_STRING("Heat Stress", r.label);
}

// TC-ML-07: multi-output, argmax=3 → Cold Stress
void test_multi_argmax_cold_stress(void) {
    float scores[] = {0.0f, 0.0f, 0.0f, 1.0f};
    MLResult_t r = decideLabel(scores, 4, THRESHOLD);
    TEST_ASSERT_EQUAL_STRING("Cold Stress", r.label);
}

// TC-ML-08: n=2 (fewer than 4 classes) — clamped correctly, no overflow
void test_two_class_clamped(void) {
    float scores[] = {0.3f, 0.7f};
    MLResult_t r = decideLabel(scores, 2, THRESHOLD);
    TEST_ASSERT_EQUAL_STRING("Disease Risk", r.label);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.7f, r.confidence);
}

// TC-ML-09: confidence equals the winning score
void test_confidence_equals_argmax_score(void) {
    float scores[] = {0.2f, 0.6f, 0.1f, 0.1f};
    MLResult_t r = decideLabel(scores, 4, THRESHOLD);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.6f, r.confidence);
}

// TC-ML-10: label is null-terminated (no overflow)
void test_label_null_terminated(void) {
    float scores[] = {0.0f, 0.0f, 0.0f, 1.0f};
    MLResult_t r = decideLabel(scores, 4, THRESHOLD);
    // label field is char[24]; ensure it's safely terminated
    TEST_ASSERT_EQUAL(0, r.label[23]);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_single_output_anomaly);
    RUN_TEST(test_single_output_normal);
    RUN_TEST(test_single_output_at_threshold);
    RUN_TEST(test_multi_argmax_normal);
    RUN_TEST(test_multi_argmax_disease_risk);
    RUN_TEST(test_multi_argmax_heat_stress);
    RUN_TEST(test_multi_argmax_cold_stress);
    RUN_TEST(test_two_class_clamped);
    RUN_TEST(test_confidence_equals_argmax_score);
    RUN_TEST(test_label_null_terminated);
    return UNITY_END();
}
