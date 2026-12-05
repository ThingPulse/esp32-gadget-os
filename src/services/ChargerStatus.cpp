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
    Status result;
    if (reg(0x0b, result.identity)) result.read_mask |= 1;
    if (reg(0x08, result.status)) result.read_mask |= 2;
    if (reg(0x0a, result.input)) result.read_mask |= 4;
    if (reg(0x07, result.control)) result.read_mask |= 8;
    if (reg(0x00, result.input_control)) result.config_read_mask |= 1;
    if (reg(0x01, result.charge_control)) result.config_read_mask |= 2;
    if (result.read_mask == 15 && compatible(result.identity)) {
        const auto decoded = decode(result.status,result.input,result.control);
        result.valid=decoded.valid; result.usb_power=decoded.usb_power;
        result.charging=decoded.charging; result.complete=decoded.complete;
        result.qon_reset_enabled=decoded.qon_reset_enabled;
    }
    // Log transitions only, including read failures. Do not write charger
    // registers in response to a cable change without knowing the cause.
    static uint32_t previous = UINT32_MAX;
    const uint32_t signature = result.read_mask | (uint32_t(result.status)<<8) |
                               (uint32_t(result.input)<<16) | (uint32_t(result.control)<<24);
    if (signature != previous) {
        previous=signature;
        Serial.printf("[Charger] reads=%X id=%02X reg08=%02X reg0A=%02X reg07=%02X valid=%u usb=%u charging=%u\n",
          result.read_mask,result.identity,result.status,result.input,result.control,
          result.valid,result.usb_power,result.charging);
    }
    return result;
#else
    return {};
#endif
}
