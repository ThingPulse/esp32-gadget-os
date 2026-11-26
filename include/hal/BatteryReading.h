#pragma once

#include <cmath>
#include <cstdint>

namespace battery {
struct Reading {
    bool valid = false;
    float voltage = 0;
    float percent = 0;
};

inline bool plausible_voltage(float voltage)
{
    return std::isfinite(voltage) && voltage >= 2.5f && voltage <= 4.5f;
}

// Wiring: https://thingpulse.com/wp-content/uploads/2023/01/ePulseFeather_Schematic_20221230.pdf
// Grande ePulse Feather: R12 = 2.2 MOhm above R13 = 4.7 MOhm, GPIO35.
inline Reading from_divider(float millivolts)
{
    const float voltage = millivolts * (6.9f / 4.7f) / 1000.0f;
    if (!plausible_voltage(voltage)) return {};
    // Approximate single-cell LiPo discharge curve, not a fuel-gauge measurement.
    constexpr float volts[] = {3.3f, 3.5f, 3.65f, 3.7f, 3.75f, 3.8f, 3.9f, 4.0f, 4.1f, 4.2f};
    constexpr float levels[] = {0, 5, 10, 20, 30, 45, 60, 75, 90, 100};
    float percent = voltage >= 4.2f ? 100 : 0;
    for (unsigned i = 1; i < sizeof(volts) / sizeof(volts[0]); ++i) {
        if (voltage >= volts[i - 1] && voltage < volts[i]) {
            percent = levels[i - 1] + (voltage - volts[i - 1]) *
                (levels[i] - levels[i - 1]) / (volts[i] - volts[i - 1]);
            break;
        }
    }
    return {true, voltage, percent};
}

// Registers 0x02 (VCELL, 78.125 uV/LSB) and 0x04 (SOC, 1/256 %/LSB):
// https://www.analog.com/media/en/technical-documentation/data-sheets/MAX17048-MAX17049.pdf
inline Reading from_max17048(uint16_t vcell, uint16_t soc)
{
    const float voltage = vcell * 0.000078125f;
    if (!plausible_voltage(voltage)) return {};
    const float percent = soc / 256.0f;
    return {true, voltage, percent > 100 ? 100 : percent};
}

// Called on the UI thread after display/touch initialization.
Reading read();
} // namespace battery
