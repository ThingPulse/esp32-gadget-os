#pragma once
#include <cstdint>

// Gate the data interface from debounced charger evidence. Start enabled so
// early boot/flashing still works; even a battery-only boot eventually detaches.
class UsbPowerGate {
public:
  enum class Action { None, Attach, Detach };
  Action update(bool valid, bool power, bool host_active, uint32_t now) {
    // A live host overrides charger faults. Bad reads alone never detach USB.
    if (host_active) { candidate_=true; since_=now; return Action::None; }
    if (!valid) { candidate_=enabled_; since_=now; return Action::None; }
    if (!initialized_ || power != candidate_) {
      initialized_=true; candidate_=power; since_=now;
    }
    if (candidate_ == enabled_ || uint32_t(now-since_) < 500) return Action::None;
    enabled_=candidate_;
    return enabled_ ? Action::Attach : Action::Detach;
  }
private:
  bool initialized_=false, enabled_=true, candidate_=true;
  uint32_t since_=0;
};

// Called on the main loop after shared I2C initialization; no-op on other boards.
void usb_reconnect_poll();

struct UsbRecoveryDiagnostics {
  uint32_t completed=0, detached=0, phy_config=0;
  bool host_active=false, held_off=false;
};
UsbRecoveryDiagnostics usb_reconnect_diagnostics();
