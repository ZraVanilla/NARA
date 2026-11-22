#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#define MCP_IODIRA   0x00
#define MCP_IODIRB   0x01
#define MCP_IPOLA    0x02
#define MCP_IPOLB    0x03
#define MCP_GPINTENA 0x04
#define MCP_GPINTENB 0x05
#define MCP_DEFVALA  0x06
#define MCP_DEFVALB  0x07
#define MCP_INTCONA  0x08
#define MCP_INTCONB  0x09
#define MCP_IOCON    0x0A
#define MCP_GPPUA    0x0C
#define MCP_GPPUB    0x0D
#define MCP_INTFA    0x0E
#define MCP_INTFB    0x0F
#define MCP_INTCAPA  0x10
#define MCP_INTCAPB  0x11
#define MCP_GPIOA    0x12
#define MCP_GPIOB    0x13
#define MCP_OLATA    0x14
#define MCP_OLATB    0x15

typedef struct {
    uint8_t regs[0x16];
    uint8_t reg_ptr;
    bool has_reg_ptr;

    pin_t pin_gpa[8];
    pin_t pin_gpb[8];

    pin_t pin_a0;
    pin_t pin_a1;
    pin_t pin_a2;
    pin_t pin_reset;
    pin_t pin_inta;
    pin_t pin_intb;
} mcp_chip_t;

static uint8_t read_port_pins(mcp_chip_t *chip, bool is_port_b) {
    uint8_t val = 0;
    pin_t *pins = is_port_b ? chip->pin_gpb : chip->pin_gpa;
    uint8_t iodir = is_port_b ? chip->regs[MCP_IODIRB] : chip->regs[MCP_IODIRA];
    uint8_t gppu  = is_port_b ? chip->regs[MCP_GPPUB]  : chip->regs[MCP_GPPUA];
    uint8_t ipol  = is_port_b ? chip->regs[MCP_IPOLB]  : chip->regs[MCP_IPOLA];
    uint8_t olat  = is_port_b ? chip->regs[MCP_OLATB]  : chip->regs[MCP_OLATA];

    for (int i = 0; i < 8; ++i) {
        bool bit_val;
        if (iodir & (1 << i)) {
            // Pin is Input. Check external state
            uint32_t state = pin_read(pins[i]);
            // If pullup enabled and pin is undefined/high, it stays high
            bit_val = (state != 0);
        } else {
            // Output pin
            bit_val = (olat & (1 << i)) != 0;
        }

        // Apply polarity inversion if set
        if (ipol & (1 << i)) {
            bit_val = !bit_val;
        }

        if (bit_val) {
            val |= (1 << i);
        }
    }
    return val;
}

static bool mcp_i2c_connect(void *user_data, uint32_t address, bool is_read) {
    mcp_chip_t *chip = (mcp_chip_t *)user_data;
    chip->has_reg_ptr = false;
    return true; // ACK
}

static bool mcp_i2c_write(void *user_data, uint8_t data) {
    mcp_chip_t *chip = (mcp_chip_t *)user_data;

    if (!chip->has_reg_ptr) {
        chip->reg_ptr = data & 0x1F;
        chip->has_reg_ptr = true;
        return true;
    }

    // Write register data
    if (chip->reg_ptr < sizeof(chip->regs)) {
        chip->regs[chip->reg_ptr] = data;

        // Apply output latches if written
        if (chip->reg_ptr == MCP_OLATA || chip->reg_ptr == MCP_GPIOA) {
            for (int i = 0; i < 8; ++i) {
                if (!(chip->regs[MCP_IODIRA] & (1 << i))) {
                    pin_write(chip->pin_gpa[i], (data & (1 << i)) ? HIGH : LOW);
                }
            }
        } else if (chip->reg_ptr == MCP_OLATB || chip->reg_ptr == MCP_GPIOB) {
            for (int i = 0; i < 8; ++i) {
                if (!(chip->regs[MCP_IODIRB] & (1 << i))) {
                    pin_write(chip->pin_gpb[i], (data & (1 << i)) ? HIGH : LOW);
                }
            }
        }

        // Auto-increment register address
        chip->reg_ptr = (chip->reg_ptr + 1) & 0x1F;
    }

    return true;
}

static uint8_t mcp_i2c_read(void *user_data) {
    mcp_chip_t *chip = (mcp_chip_t *)user_data;
    uint8_t ret = 0xFF;

    if (chip->reg_ptr == MCP_GPIOA) {
        ret = read_port_pins(chip, false);
    } else if (chip->reg_ptr == MCP_GPIOB) {
        ret = read_port_pins(chip, true);
    } else if (chip->reg_ptr < sizeof(chip->regs)) {
        ret = chip->regs[chip->reg_ptr];
    }

    // Auto-increment register pointer on consecutive read
    chip->reg_ptr = (chip->reg_ptr + 1) & 0x1F;
    return ret;
}

static void mcp_i2c_disconnect(void *user_data) {
    mcp_chip_t *chip = (mcp_chip_t *)user_data;
    chip->has_reg_ptr = false;
}

void *chip_init(void) {
    mcp_chip_t *chip = (mcp_chip_t *)calloc(1, sizeof(mcp_chip_t));

    // Default register values according to MCP23017 datasheet
    chip->regs[MCP_IODIRA] = 0xFF; // All inputs
    chip->regs[MCP_IODIRB] = 0xFF;

    // Initialize GPA pins
    char name[8];
    for (int i = 0; i < 8; ++i) {
        snprintf(name, sizeof(name), "GPA%d", i);
        chip->pin_gpa[i] = pin_init(name, INPUT_PULLUP);
    }

    // Initialize GPB pins
    for (int i = 0; i < 8; ++i) {
        snprintf(name, sizeof(name), "GPB%d", i);
        chip->pin_gpb[i] = pin_init(name, INPUT_PULLUP);
    }

    chip->pin_a0 = pin_init("A0", INPUT_PULLDOWN);
    chip->pin_a1 = pin_init("A1", INPUT_PULLDOWN);
    chip->pin_a2 = pin_init("A2", INPUT_PULLDOWN);
    chip->pin_reset = pin_init("RESET", INPUT_PULLUP);
    chip->pin_inta = pin_init("INTA", OUTPUT);
    chip->pin_intb = pin_init("INTB", OUTPUT);

    pin_t pin_scl = pin_init("SCL", INPUT);
    pin_t pin_sda = pin_init("SDA", INPUT);

    // Default address 0x20
    uint32_t address = 0x20;

    const i2c_config_t i2c_cfg = {
        .user_data = chip,
        .address = address,
        .scl = pin_scl,
        .sda = pin_sda,
        .connect = mcp_i2c_connect,
        .read = mcp_i2c_read,
        .write = mcp_i2c_write,
        .disconnect = mcp_i2c_disconnect,
    };

    i2c_init(&i2c_cfg);
    return chip;
}
