#include "hal/PowerSaving.h"
#include <cassert>
int main() {
    using namespace power_saving;
    Preferences p;
    assert(stage(p, 10000000, false) == Stage::Awake);
    p.enabled = true;
    assert(stage(p, 59999, false) == Stage::Awake);
    assert(stage(p, 60000, false) == Stage::Dimmed);
    assert(stage(p, 359999, false) == Stage::Dimmed);
    assert(stage(p, 360000, false) == Stage::Sleep);
    assert(stage(p, 360000, true) == Stage::Awake);
    assert(stage(p, 0, false) == Stage::Awake);
    p.sleep_seconds = 0;
    assert(stage(p, 0xffffffff, false) == Stage::Dimmed);
    p.dim_seconds = 0xffffffff; p.sleep_seconds = 0xffffffff;
    assert(stage(p, 0xffffffff, false) == Stage::Awake); // No arithmetic overflow.
}
