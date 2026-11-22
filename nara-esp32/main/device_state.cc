#include "device_state.h"

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"

namespace {
constexpr const char *kTag = "nara_state";
portMUX_TYPE g_state_mux = portMUX_INITIALIZER_UNLOCKED;
} // namespace

namespace nara {

DeviceStateMachine &DeviceStateMachine::Instance() {
    static DeviceStateMachine instance;
    return instance;
}

const char *DeviceStateMachine::StateName(nara_device_state_t state) {
    switch (state) {
        case NARA_STATE_STARTING:         return "starting";
        case NARA_STATE_WIFI_CONFIGURING: return "wifi_configuring";
        case NARA_STATE_BOOTSTRAPPING:    return "bootstrapping";
        case NARA_STATE_ACTIVATING:       return "activating";
        case NARA_STATE_IDLE:             return "idle";
        case NARA_STATE_LEARNING:         return "learning";
        case NARA_STATE_PRACTICE:         return "practice";
        case NARA_STATE_CODING:           return "coding";
        case NARA_STATE_LISTENING:        return "listening";
        case NARA_STATE_SPEAKING:         return "speaking";
        case NARA_STATE_FATAL_ERROR:      return "fatal_error";
        default:                          return "unknown";
    }
}

nara_device_state_t DeviceStateMachine::GetState() const {
    portENTER_CRITICAL(&g_state_mux);
    nara_device_state_t current = state_;
    portEXIT_CRITICAL(&g_state_mux);
    return current;
}

bool DeviceStateMachine::TransitionTo(nara_device_state_t next) {
    StateCallback cb;
    portENTER_CRITICAL(&g_state_mux);
    nara_device_state_t prev = state_;
    if (prev == next) {
        portEXIT_CRITICAL(&g_state_mux);
        return false;
    }
    state_ = next;
    cb = on_changed_;
    portEXIT_CRITICAL(&g_state_mux);

    ESP_LOGI(kTag, "State transition: %s -> %s", StateName(prev), StateName(next));
    if (cb) {
        cb(prev, next);
    }
    return true;
}

bool DeviceStateMachine::IsBusy() const {
    nara_device_state_t st = GetState();
    return st == NARA_STATE_BOOTSTRAPPING ||
           st == NARA_STATE_LISTENING ||
           st == NARA_STATE_SPEAKING;
}

void DeviceStateMachine::SetOnStateChanged(StateCallback cb) {
    portENTER_CRITICAL(&g_state_mux);
    on_changed_ = std::move(cb);
    portEXIT_CRITICAL(&g_state_mux);
}

} // namespace nara

extern "C" {

nara_device_state_t nara_state_get(void) {
    return nara::DeviceStateMachine::Instance().GetState();
}

void nara_state_set(nara_device_state_t next) {
    nara::DeviceStateMachine::Instance().TransitionTo(next);
}

const char *nara_state_name(nara_device_state_t state) {
    return nara::DeviceStateMachine::StateName(state);
}

bool nara_state_is_busy(void) {
    return nara::DeviceStateMachine::Instance().IsBusy();
}

} // extern "C"
