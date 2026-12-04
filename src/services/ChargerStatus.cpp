#include "hal/ChargerStatus.h"
#if defined(ARDUINO) && defined(COLOR_KIT_PRO_V3)
#include <Arduino.h>
#include <LovyanGFX.hpp>
namespace {
constexpr uint8_t address = 0x6a;
bool reg(uint8_t index, uint8_t &value) {
    return lgfx::i2c::readRegister(0, address, index, &value, 1, 400000).has_value();
}
}
#endif

void charger::begin() {
#if defined(ARDUINO) && defined(COLOR_KIT_PRO_V3)
    uint8_t identity, control, verify;
    if (!reg(0x0b, identity) || !compatible(identity) || !reg(0x07, control)) {
        Serial.println("[Charger] BQ25619 unavailable; QON configuration unchanged");
        return;
    }
    // Do not replay a pending ship-mode or input-detection command.
    if (control & 0xa0) {
        Serial.println("[Charger] REG07 busy; QON configuration unchanged");
        return;
    }
    // Only enable QON reset and allow it with VBUS. Preserve charge settings.
    const uint8_t desired = control | 0x14;
    const bool written = control == desired ||
        lgfx::i2c::writeRegister8(0, address, 0x07, desired, 0, 400000).has_value();
    const bool ok = written && reg(0x07, verify) && (verify & 0x34) == 0x14;
    Serial.printf("[Charger] QON reset with USB: %s (hold up to 12 seconds)\n", ok ? "enabled" : "FAILED");
#endif
}

charger::Status charger::read() {
#if defined(ARDUINO) && defined(COLOR_KIT_PRO_V3)
    uint8_t identity, status, input, control;
    if (!reg(0x0b, identity) || !compatible(identity) || !reg(0x08, status) ||
        !reg(0x0a, input) || !reg(0x07, control)) return {};
    return decode(status, input, control);
#else
    return {};
#endif
}
