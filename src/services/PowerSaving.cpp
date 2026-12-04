#include "hal/PowerSaving.h"
#include "services/ConfigStoreService.h"
#include <algorithm>
namespace power_saving {
namespace {
Preferences current;
Preferences sanitize(Preferences p) {
    p.dim_seconds = std::max<uint32_t>(15, std::min<uint32_t>(3600, p.dim_seconds));
    p.sleep_seconds = std::min<uint32_t>(86400, p.sleep_seconds);
    if (p.sleep_seconds && p.sleep_seconds < 30) p.sleep_seconds = 30;
    p.dim_percent = std::max(1U, std::min(50U, p.dim_percent));
    return p;
}
}
const Preferences &preferences() { return current; }
void load() {
    auto &cfg = ConfigStoreService::instance();
    if (!cfg.begin() || !cfg.load("power")) return;
    Preferences p;
    p.enabled = cfg.get_bool("enabled", false);
    p.dim_seconds = std::max(15, cfg.get_int("dim_seconds", 60));
    p.sleep_seconds = std::max(0, cfg.get_int("sleep_seconds", 300));
    p.dim_percent = std::max(1, cfg.get_int("dim_percent", 10));
    current = sanitize(p);
}
bool save(const Preferences &value) {
    auto &cfg = ConfigStoreService::instance();
    if (!cfg.begin() || !cfg.load("power")) return false;
    auto p = sanitize(value);
    cfg.set("enabled", p.enabled);
    cfg.set("dim_seconds", int(p.dim_seconds));
    cfg.set("sleep_seconds", int(p.sleep_seconds));
    cfg.set("dim_percent", int(p.dim_percent));
    if (!cfg.save()) return false;
    current = p;
    settings_changed();
    return true;
}
}
