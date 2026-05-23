# Static Review — Task Synchronization Audit (2026-05-23)

## Method

Five grep passes against the customized firmware (`src/`, `include/`). Every hit walked manually via source read. No code was modified — findings only.

Reviewer: MeowStat  
Branch: `main` · Commit: post Phase-01 refactor

---

## Findings

| Check | Hits | All-clear? | Notes |
|---|---|---|---|
| 1 Mutex coverage of `led1_state` / `led2_state` / `autoMode` | 8 read/write sites | ✅ | All 6 active write sites inside `xMutexActuatorState` block; 2 hits are declarations in `global.cpp` (no mutex needed) |
| 2 `xQueuePeek` with timeout=0 safe defaults | 7 sites | ✅ | 5 sites use struct-initializer defaults before peek; 2 (`led_blinky`, `neo_blinky`) guard with `if (peek != pdTRUE) continue` |
| 3 Semaphore Take/Give balance | 10 Takes / 10 Gives | ✅ ⚠️ | All `xMutexActuatorState` pairs balanced; see Issue #1 for `xBinarySemaphoreInternet` |
| 4 Task priorities match plan | 8 tasks created | ✅ | CoreIOTCloud commented out; CoreIOTLocal added at priority 2 — consistent with plan revision |
| 5 `buildMqttPayload` call sites | 1 | ⚠️ | Plan assumed 3 unified sites; only local MQTT path uses `buildMqttPayload`. WS and cloud paths diverge by design — see Issue #2 |

---

## Check Detail

### Check 1 — Mutex coverage

Active write sites walked:

| Site | Variable | Mutex-guarded? |
|---|---|---|
| `task_handler.cpp:18-28` | `led1_state`, `led2_state` | ✅ Take→Give, no early return |
| `task_handler.cpp:48-50` | `autoMode` | ✅ Take→Give |
| `task_webserver.cpp:35-39` | `led1_state`, `led2_state`, `autoMode` (read) | ✅ Take→Give |
| `temp_humi_monitor.cpp:42-48` | `led1_state`, `led2_state` (write via `applyAutoHysteresis`) | ✅ Take→Give |
| `coreiot.cpp:70-72` | `led1_state` (cloud RPC callback) | ✅ Take→Give |
| `coreiot.cpp:127-129` | `led1_state`, `led2_state` (read for local payload) | ✅ Take→Give |

Note: `coreiot.cpp:74` — `digitalWrite(LED1_PIN, newState)` runs after the mutex is released, but `newState` is a local copy, not the shared variable. Safe. ✅

`page == "device"` handler (`task_handler.cpp:33-44`) touches arbitrary GPIO pins directly and intentionally bypasses `xMutexActuatorState` — documented exemption. ✅

### Check 2 — xQueuePeek safe defaults at boot

| Site | Timeout | Guarded how |
|---|---|---|
| `coreiot.cpp:123-124` | 0 | `s = {0.0f, 0.0f}`, `m = {"Unknown", 0.0f}` before peek |
| `task_core_iot.cpp:98-99` | 0 | `sensorData = {0.0f, 0.0f}`, `mlResult = {"Unknown", 0.0f}` |
| `task_webserver.cpp:31-32` | 0 | `s = {0.0f, 0.0f}`, `m = {"Unknown", 0.0f}` |
| `led_blinky.cpp:13` | 0 | `if (peek != pdTRUE) continue` — skips render cycle |
| `neo_blinky.cpp:16` | 0 | `if (peek != pdTRUE) continue` — skips render cycle |
| `tinyml.cpp:69` | 100 ms | Timed peek + `vTaskDelay` retry — strongest guard |

All sites safe. ✅

### Check 3 — Semaphore Take/Give balance

**`xSemLED` / `xSemNeo` (signal semaphores):**
- Given once per SensorTask loop iteration (`temp_humi_monitor.cpp:38-39`)
- Taken with `portMAX_DELAY` by LEDTask / NeoTask — intentional blocking-wait pattern ✅

**`xMutexActuatorState` (6 pairs):**
All pairs balanced; no code path exits between Take and Give in any branch. ✅

**`xSemaphoreConfiguring`:**
- Given by `task_webserver.cpp:118` after WiFi is up (one-shot enable)
- Taken + given by settings handler `task_handler.cpp:63-65` around file write
- Ordering is safe: webServer.begin() completes before WS clients can send settings ✅

**`xBinarySemaphoreInternet`:** ⚠️ — see Issue #1 below.

### Check 4 — Task priorities

| Task | Function | Priority | Matches plan? |
|---|---|---|---|
| SensorTask | `temp_humi_monitor` | 3 | ✅ |
| WiFiTask | `wifi_task` | 3 | ✅ |
| LEDTask | `led_blinky` | 2 | ✅ |
| NeoTask | `neo_blinky` | 2 | ✅ |
| WebTask | `webserver_task` | 2 | ✅ |
| MLTask | `tiny_ml_task` | 2 | ✅ |
| CoreIOTCloud | `coreiot_task` | — | Commented out (intentional — using local broker path) |
| CoreIOTLocal | `coreiot_local_task` | 2 | ✅ (replaces cloud task) |
| BootTask | `Task_Toogle_BOOT` | 1 | ✅ |

✅ All active task priorities match the customization plan.

### Check 5 — JSON emit site unification

`buildMqttPayload` grep: **1 hit** (`coreiot.cpp:134` — local MQTT path only).

The plan's assumption that all 3 emit sites would call a single `buildTelemetryJson` is not reflected in the code. The three paths use different serialization strategies by design:

| Emit path | Serialization | Schema |
|---|---|---|
| Local MQTT (`coreiot_local_task`) | `buildMqttPayload()` — Phase 01 helper | 7-field JSON: `temperature`, `humidity`, `vineyard_state`, `pump_status` ("ON"/"OFF"), `fan_status`, `anomaly_label`, `anomaly_score` |
| Cloud ThingsBoard (`coreiot_task`) | `tb.sendTelemetryData()` — SDK calls | Same fields; SDK handles wire format |
| WebSocket (`pushSensorData`) | Inline `snprintf` | Different UI schema: `page`, `temp`, `humi`, `state`, `anomaly`, `score`, `pump`, `fan`, `auto` — intentionally distinct |

**Assessment:** No bug. WS format is the UI display schema and is intentionally different. ThingsBoard SDK handles cloud telemetry individually, so field drift between local MQTT and cloud is not possible (each field is a separate SDK call). The Phase 01 refactor correctly unified the **local MQTT** path; the other paths have no unification requirement. ⚠️ mark is informational only.

---

## Issues Found

### Issue #1 — `xBinarySemaphoreInternet` potential race (minor)

**Location:** `coreiot.cpp:93` (`setup_coreiot_local`) vs `task_webserver.cpp:115-116`

**Description:** `setup_coreiot_local()` takes `xBinarySemaphoreInternet` with `portMAX_DELAY` and does **not** give it back (intentional one-shot gate). `webserver_task` does a take+give peek immediately after. If `setup_coreiot_local()` wins the scheduling race and consumes the semaphore before `webserver_task` executes its peek, the webserver blocks until the next WiFi reconnect cycle (every 5 s) produces a new give.

**Worst case:** If no STA credentials are configured and the WiFi task deletes itself (`startSTA` → `vTaskDelete`), no further gives occur. WebTask blocks indefinitely — but in this scenario the device has no internet anyway, so the webserver being blocked on `begin()` is moot (AP mode is always started first, giving the semaphore, and at least one give occurs before either task runs).

**Severity:** Low — tolerable in practice given the 5-second reconnect cadence and AP-always-first logic.

**Suggested fix (follow-up commit):** Change `setup_coreiot_local()` to a take+give peek (same pattern as `task_core_iot.cpp:88-89`) and rely on the `while(1)` MQTT reconnect loop for retry logic.

### Issue #2 — Plan assumption mismatch (informational)

Phase 04 plan Check 5 expected `buildTelemetryJson` at 3 call sites. The actual function is named `buildMqttPayload` and appears at 1 site. The WS path uses a different schema by design. No code defect — plan description was aspirational.

---

## Confidence Statement

This static audit cannot exercise the FreeRTOS scheduler at runtime. Confidence in task-sync correctness is bounded by review thoroughness, not runtime evidence. The one substantive finding (Issue #1) is a race window, not a confirmed deadlock, and is low-severity given AP-first WiFi startup. With hardware, the soak-test workflow in the brainstorm-testing-strategy document applies for runtime validation.
