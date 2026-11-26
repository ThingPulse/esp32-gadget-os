#include "hal/BatteryReading.h"

#if defined(ARDUINO)
#include <Arduino.h>
#if defined(COLOR_KIT_PRO)
#include <LovyanGFX.hpp>
#endif
#endif

battery::Reading battery::read()
{
#if defined(ARDUINO) && defined(COLOR_KIT_PRO)
    // Reuse LovyanGFX's I2C0 transaction locking and pin configuration.
    // Do not initialize Wire on the bus owned by the touch controller.
    uint8_t data[4] = {};
    if (!lgfx::i2c::readRegister(0, 0x36, 0x02, data, sizeof(data), 400000).has_value())
        return {};
    return from_max17048((uint16_t(data[0]) << 8) | data[1],
                        (uint16_t(data[2]) << 8) | data[3]);
#elif defined(ARDUINO)
    static bool initialized = false;
    if (!initialized) {
        pinMode(35, INPUT);
        analogSetPinAttenuation(35, ADC_11db);
        initialized = true;
    }
    uint32_t total = 0;
    for (int i = 0; i < 8; ++i) total += analogReadMilliVolts(35);
    return from_divider(total / 8.0f);
#else
    // Desktop has no device battery sensor.
    return {};
#endif
}
