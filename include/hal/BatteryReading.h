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
constexpr uint8_t gauge_registers[] = {0x02, 0x04, 0x06, 0x08, 0x0a, 0x0c, 0x14, 0x16, 0x18, 0x1a};
struct Details {
    Reading reading;
    uint16_t raw[10]{}, burst[10]{};
    uint16_t raw_valid = 0, burst_valid = 0;
    bool gauge = false;
    bool diagnostics_valid = false;
    float divider_voltage = 0;
    float rate = 0; // Signed percentage points per hour, not current.
    uint16_t mode = 0, version = 0, config = 0, status = 0;
    uint16_t hibernate = 0, voltage_alert = 0, reset_id = 0;
};
inline float charge_rate(uint16_t raw) {
    return (raw & 0x8000 ? int(raw) - 65536 : int(raw)) * 0.208f;
}
Details read_details();
} // namespace battery
