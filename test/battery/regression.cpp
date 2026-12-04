#include "hal/BatteryReading.h"
#include <cassert>
#include <limits>

int main()
{
    using namespace battery;
    assert(std::fabs(charge_rate(100) - 20.8f) < .001f);
    assert(std::fabs(charge_rate(0xff9c) + 20.8f) < .001f);
    assert(charge_rate(0) == 0);
    assert(!from_divider(0).valid);
    assert(!from_divider(3300).valid);
    assert(!from_divider(std::numeric_limits<float>::quiet_NaN()).valid);
    auto full = from_divider(4200.0f * 4.7f / 6.9f);
    assert(full.valid && full.percent > 99.9f);
    assert(from_divider(3300.0f * 4.7f / 6.9f).percent < 0.1f);
    float previous = 0;
    for (int mv = 3300; mv <= 4200; ++mv) {
        auto reading = from_divider(mv * 4.7f / 6.9f);
        assert(reading.valid && reading.percent >= previous && reading.percent <= 100);
        previous = reading.percent;
    }
    auto gauge = from_max17048(51200, 0x3280);
    assert(gauge.valid && gauge.voltage == 4.0f && gauge.percent == 50.5f);
    assert(from_max17048(51200, 0xffff).percent == 100);
    assert(from_max17048(51200, 0).percent == 0);
    assert(!from_max17048(0, 0).valid);
    assert(!from_max17048(0xffff, 0xffff).valid);
}
