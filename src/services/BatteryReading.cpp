#include "hal/BatteryReading.h"

#if defined(ARDUINO)
#include <Arduino.h>
#if defined(COLOR_KIT_PRO)
#include <LovyanGFX.hpp>
#endif
#endif

#if defined(ARDUINO) && !defined(COLOR_KIT_PRO)
static float divider_millivolts()
{
    static bool initialized = false;
    if (!initialized) {
        pinMode(35, INPUT);
        analogSetPinAttenuation(35, ADC_11db);
        initialized = true;
    }
    uint32_t total = 0;
    for (int i = 0; i < 8; ++i) total += analogReadMilliVolts(35);
    return total / 8.0f;
}
#endif

#if defined(ARDUINO) && defined(COLOR_KIT_PRO)
static bool read_gauge_word(uint8_t address, uint16_t &value)
{
    uint8_t bytes[2]{};
    // Separate 16-bit transaction for each register, MSB first.
    if (!lgfx::i2c::readRegister(0, 0x36, address, bytes, 2, 400000).has_value())
        return false;
    value = (uint16_t(bytes[0]) << 8) | bytes[1];
    return true;
}
#endif

battery::Reading battery::read()
{
#if defined(ARDUINO) && defined(COLOR_KIT_PRO)
    // Reuse LovyanGFX's I2C0 transaction locking and pin configuration.
    // Do not initialize Wire on the bus owned by the touch controller.
    uint16_t voltage, soc;
    if (!read_gauge_word(0x02, voltage) || !read_gauge_word(0x04, soc)) return {};
    return from_max17048(voltage, soc);
#elif defined(ARDUINO)
    return from_divider(divider_millivolts());
#else
    // Desktop has no device battery sensor.
    return {};
#endif
}

battery::Details battery::read_details()
{
    Details d;
#if defined(ARDUINO) && !defined(COLOR_KIT_PRO)
    const float mv = divider_millivolts();
    d.reading = from_divider(mv);
    d.divider_voltage = mv / 1000.0f;
    d.diagnostics_valid = true;
#else
    d.reading = read();
#endif
#if defined(ARDUINO) && defined(COLOR_KIT_PRO)
    d.gauge = true;
    for (unsigned i = 0; i < 10; ++i)
        if (read_gauge_word(gauge_registers[i], d.raw[i])) d.raw_valid |= 1U << i;
    // Retain the previous burst reads for comparison only. Neither path writes
    // configuration or resets the gauge. Samples are sequential, not atomic.
    for (unsigned group = 0; group < 3; ++group) {
        const unsigned first = group == 0 ? 0 : group == 1 ? 2 : 6;
        const unsigned count = group == 0 ? 2 : 4;
        uint8_t bytes[8]{};
        if (lgfx::i2c::readRegister(0, 0x36, gauge_registers[first], bytes, count * 2, 400000).has_value()) {
            for (unsigned j = 0; j < count; ++j) {
                d.burst[first + j] = (uint16_t(bytes[j * 2]) << 8) | bytes[j * 2 + 1];
                d.burst_valid |= 1U << (first + j);
            }
        }
    }
    d.reading = (d.raw_valid & 3) == 3 ? from_max17048(d.raw[0], d.raw[1]) : Reading{};
    d.mode = d.raw[2]; d.version = d.raw[3]; d.hibernate = d.raw[4]; d.config = d.raw[5];
    d.voltage_alert = d.raw[6]; d.rate = charge_rate(d.raw[7]);
    d.reset_id = d.raw[8]; d.status = d.raw[9];
    d.diagnostics_valid = d.raw_valid == 0x3ff;
    Serial.printf("[Battery] single_valid=%03X burst_valid=%03X (sequential samples)\n", d.raw_valid, d.burst_valid);
    for (unsigned i = 0; i < 10; ++i)
        Serial.printf("[Battery] reg=%02X single=%04X ok=%u burst=%04X ok=%u\n",
                      gauge_registers[i], d.raw[i], !!(d.raw_valid & (1U << i)),
                      d.burst[i], !!(d.burst_valid & (1U << i)));
    if (d.raw_valid & 2)
        Serial.printf("[Battery] uncapped_SOC=%.3f%%\n", d.raw[1] / 256.0f);

#endif
    return d;
}
