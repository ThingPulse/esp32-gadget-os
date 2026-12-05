#if defined(ARDUINO) && defined(COLOR_KIT_PRO) && ARDUINO_USB_MODE == 1 && ARDUINO_USB_CDC_ON_BOOT
#include <Arduino.h>

// Arduino invokes this hook before its verbose pre-setup chip report. Configuring
// only in setup() is too late after a USB-connected reset/deep-sleep wake.
extern "C" void initVariant() {
    Serial.setTxTimeoutMs(0);
    Serial.begin(115200);
    // Route ets/log_printf through the bounded HWCDC writer as well as Serial.
    // Otherwise ROM console output can use a different USB/UART write path.
    Serial.setDebugOutput(true);
}
#endif

#include "hal/UsbReconnect.h"
#if defined(ARDUINO) && defined(COLOR_KIT_PRO_V3) && ARDUINO_USB_MODE == 1 && ARDUINO_USB_CDC_ON_BOOT
#include "hal/ChargerStatus.h"
#include <hal/usb_serial_jtag_ll.h>
namespace { UsbRecoveryDiagnostics recovery_diagnostics; }
UsbRecoveryDiagnostics usb_reconnect_diagnostics() {
    auto result=recovery_diagnostics;
    result.phy_config=USB_SERIAL_JTAG.conf0.val;
    result.host_active=HWCDC::isPlugged();
    return result;
}

void usb_reconnect_poll() {
    static UsbPowerGate gate;
    static uint32_t last_poll=0;
    const uint32_t now=millis();
    if (uint32_t(now-last_poll)<200) return;
    last_poll=now;
    const auto status=charger::read();
    // Use input-good, not charge phase or source type. A full battery or an
    // unclassified source must not disconnect an otherwise powered USB link.
    const bool input_good=(status.input & 0x80)!=0;
    const auto action=gate.update(status.valid,input_good,HWCDC::isPlugged(),now);
    if (action==UsbPowerGate::Action::Detach) {
        Serial.printf("[USB gate] holding PHY off without input power uptime_ms=%lu\n",(unsigned long)now);
        usb_serial_jtag_ll_phy_enable_pad(false);
        const usb_serial_jtag_pull_override_vals_t no_pulls={};
        usb_serial_jtag_ll_phy_enable_pull_override(&no_pulls);
        recovery_diagnostics.held_off=true;
        ++recovery_diagnostics.detached;
    } else if (action==UsbPowerGate::Action::Attach) {
        // Restore HWCDC's internal PHY setup only after input power returns.
        // Keep its queues, IRQ handlers and locks intact for concurrent logging.
        USB_SERIAL_JTAG.conf0.phy_sel=0;
        USB_SERIAL_JTAG.conf0.dp_pullup=1;
        usb_serial_jtag_ll_phy_disable_pull_override();
        usb_serial_jtag_ll_phy_enable_pad(true);
        recovery_diagnostics.held_off=false;
        ++recovery_diagnostics.completed;
        Serial.printf("[USB gate] input power returned; PHY enabled uptime_ms=%lu\n",(unsigned long)now);
    }
}
#else
void usb_reconnect_poll() {}
UsbRecoveryDiagnostics usb_reconnect_diagnostics() { return {}; }
#endif
