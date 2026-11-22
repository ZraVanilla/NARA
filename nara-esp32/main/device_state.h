#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Centralized device lifecycle state machine (inspired by xiaozhi-esp32). */
typedef enum {
    NARA_STATE_UNKNOWN = 0,
    NARA_STATE_STARTING,
    NARA_STATE_WIFI_CONFIGURING,
    NARA_STATE_BOOTSTRAPPING,
    NARA_STATE_ACTIVATING,
    NARA_STATE_IDLE,
    NARA_STATE_LEARNING,
    NARA_STATE_PRACTICE,
    NARA_STATE_CODING,
    NARA_STATE_LISTENING,
    NARA_STATE_SPEAKING,
    NARA_STATE_FATAL_ERROR,
} nara_device_state_t;

nara_device_state_t nara_state_get(void);
void nara_state_set(nara_device_state_t next);
const char *nara_state_name(nara_device_state_t state);
bool nara_state_is_busy(void);

#ifdef __cplusplus
}

#include <functional>

namespace nara {

class DeviceStateMachine {
public:
    using StateCallback = std::function<void(nara_device_state_t prev, nara_device_state_t next)>;

    static DeviceStateMachine &Instance();

    nara_device_state_t GetState() const;
    bool TransitionTo(nara_device_state_t next);
    bool IsBusy() const;
    void SetOnStateChanged(StateCallback cb);
    static const char *StateName(nara_device_state_t state);

private:
    DeviceStateMachine() = default;
    nara_device_state_t state_ = NARA_STATE_UNKNOWN;
    StateCallback on_changed_;
};

} // namespace nara
#endif
