#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    GAMEPAD_EVENT_NONE = 0,
    GAMEPAD_EVENT_UP,
    GAMEPAD_EVENT_DOWN,
    GAMEPAD_EVENT_LEFT,
    GAMEPAD_EVENT_RIGHT,
    GAMEPAD_EVENT_A,
    GAMEPAD_EVENT_B,
    GAMEPAD_EVENT_X,
    GAMEPAD_EVENT_Y,
} gamepad_event_t;

typedef struct {
    int16_t joy_x;
    int16_t joy_y;
    uint8_t buttons;
    bool mcp23017_ready;
    bool ads1115_ready;
} gamepad_state_t;

/* Initialize MCP23017 buttons and ADS1115 joysticks on the shared I2C bus. */
bool gamepad_init(void);

/* Latest sampled state. The pointer remains owned by the driver. */
const gamepad_state_t *gamepad_get_state(void);

/* Override in main.c. Called once for every debounced press/direction edge. */
void gamepad_on_event(gamepad_event_t event);

#ifdef __cplusplus
}
#endif
