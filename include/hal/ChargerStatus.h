#pragma once
#include <cstdint>

namespace charger {
// BQ25619, TI SLUSDF8F. USB means usable VBUS, not cable/host enumeration.
struct Status {
    bool valid = false;
    bool usb_power = false;
    bool charging = false;
    bool complete = false;
    bool qon_reset_enabled = false;
    uint8_t identity = 0, status = 0, input = 0, control = 0;
    uint8_t input_control=0, charge_control=0, config_read_mask=0;
    uint8_t read_mask = 0; // Bits 0..3: identity, REG08, REG0A, REG07 successfully read.
};
inline bool compatible(uint8_t identity) { return (identity & 0x7c) == 0x2c; }
inline Status decode(uint8_t status, uint8_t input, uint8_t control) {
    const unsigned source = status >> 5;
    const bool usb = (input & 0x80) && (status & 4) && (source == 1 || source == 3);
    const unsigned phase = (status >> 3) & 3;
    return {true, usb, usb && (phase == 1 || phase == 2), usb && phase == 3,
            (control & 0x34) == 0x14};
}
// Call after lcd.init() establishes shared I2C0. Never initializes Wire.
void begin();
Status read();
}
