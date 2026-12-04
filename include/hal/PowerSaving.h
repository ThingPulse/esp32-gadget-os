#pragma once
#include <cstdint>
namespace power_saving {
struct Preferences {
    bool enabled = false;
    uint32_t dim_seconds = 60;
    uint32_t sleep_seconds = 300; // Additional time after dimming; zero disables sleep.
    unsigned dim_percent = 10;
};
enum class Stage { Awake, Dimmed, Sleep };
inline Stage stage(const Preferences &p, uint32_t idle_ms, bool inhibited)
{
    if (!p.enabled || inhibited) return Stage::Awake;
    if (p.sleep_seconds && uint64_t(idle_ms) >= (uint64_t(p.dim_seconds) + p.sleep_seconds) * 1000)
        return Stage::Sleep;
    return uint64_t(idle_ms) >= uint64_t(p.dim_seconds) * 1000 ? Stage::Dimmed : Stage::Awake;
}
const Preferences &preferences();
void load();
bool save(const Preferences &value);
// Implemented by the display loop, called after a successful settings change.
void settings_changed();
}
