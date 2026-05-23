#pragma once
#include "config.h"

struct AutoDecision {
    bool pump;
    bool fan;
};

/** Returns next pump/fan state given current humidity and prior state.
 *  Symmetric hysteresis: ON and OFF use different thresholds to prevent flapping. */
inline AutoDecision applyAutoHysteresis(float rh, bool curPump, bool curFan) {
    AutoDecision d{curPump, curFan};
    if (rh <  AUTO_PUMP_HUMID_ON  && !curPump) d.pump = true;
    else if (rh >= AUTO_PUMP_HUMID_OFF &&  curPump) d.pump = false;
    if (rh >  AUTO_FAN_HUMID_ON   && !curFan)  d.fan  = true;
    else if (rh <= AUTO_FAN_HUMID_OFF  &&  curFan)  d.fan  = false;
    return d;
}
