#pragma once
#include "ml_result.h"
#include <string.h>

static const char* const ML_CLASS_LABELS[] = {
    "Normal", "Disease Risk", "Heat Stress", "Cold Stress"
};
static const int ML_CLASS_LABELS_N = 4;

/** Converts raw model output scores to a labelled MLResult_t.
 *  n=1 → anomaly-threshold branch; n>=2 → argmax over CLASS_LABELS (clamped to 4). */
inline MLResult_t decideLabel(const float* scores, int n, float anomalyThreshold) {
    MLResult_t r = {"Normal", 0.0f};
    if (n >= 2) {
        int best = 0;
        float bestScore = scores[0];
        int clamped = (n < ML_CLASS_LABELS_N) ? n : ML_CLASS_LABELS_N;
        for (int i = 1; i < clamped; i++) {
            if (scores[i] > bestScore) { bestScore = scores[i]; best = i; }
        }
        strncpy(r.label, ML_CLASS_LABELS[best], sizeof(r.label) - 1);
        r.confidence = bestScore;
    } else {
        strncpy(r.label, scores[0] > anomalyThreshold ? "Anomaly" : "Normal",
                sizeof(r.label) - 1);
        r.confidence = scores[0];
    }
    r.label[sizeof(r.label) - 1] = '\0';
    return r;
}
