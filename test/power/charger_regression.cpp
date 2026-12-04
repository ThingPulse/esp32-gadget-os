#include "hal/ChargerStatus.h"
#include <cassert>
int main() {
    assert(!charger::Status{}.valid);
    assert(charger::compatible(0x2c));
    assert(!charger::compatible(0));
    assert(!charger::compatible(0xff));
    for (unsigned source = 0; source < 8; ++source) {
        for (unsigned phase = 0; phase < 4; ++phase) {
            const auto reg = static_cast<uint8_t>((source << 5) | (phase << 3) | 4);
            auto s = charger::decode(reg, 0x80, 0x5c);
            const bool external = source == 1 || source == 3;
            assert(s.valid && s.usb_power == external);
            assert(s.charging == (external && (phase == 1 || phase == 2)));
            assert(s.complete == (external && phase == 3));
            assert(s.qon_reset_enabled);
            assert(!charger::decode(reg, 0, 0x5c).usb_power);
            assert(!charger::decode(reg & ~4, 0x80, 0x5c).usb_power);
        }
    }
    assert(!charger::decode(0, 0, 0x4c).qon_reset_enabled); // POR: reset excludes VBUS
    assert(!charger::decode(0, 0, 0x58).qon_reset_enabled); // Reset disabled
    assert(!charger::decode(0, 0, 0x7c).qon_reset_enabled); // BATFET disabled
    assert(!charger::read().valid); // Unsupported boards/simulator
}
