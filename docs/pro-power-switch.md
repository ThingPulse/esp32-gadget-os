# Color Kit Pro power switch

In normal Pro firmware, pull the switch down and release it to turn the device
off (ESP32 deep sleep, LCD asleep, backlight off). Pull down again to wake it.
Wake performs a normal boot into the home screen, preserving saved settings;
unsaved edits and in-memory app state do not survive. The wake gesture must be
released before another pull can switch the device off.

The original Pro uses the active-high GPIO1 contact with an external
10 kΩ pulldown. Pro v3 uses GPIO1 active-low with the schematic's 10 kΩ pull-up. Internal pulls are disabled. Press-in and push-up are unchanged.
The switch is debounced for 40 ms on each edge; sleep begins after release so
the same pull cannot immediately wake the device. Firmware installation blocks
sleep; pull again after the update completes. Standalone diagnostic and display
benchmark builds do not include this behavior.

Deep sleep is not battery disconnection: the regulator, touch controller, gauge
and other board circuitry remain powered. Measure actual battery current on the
prototype; no battery-life claim is implied. USB serial disconnects during sleep.

## Verification

Host regression test (bounce, held wake gesture, repeated pulls, timer wrap):

```sh
c++ -std=c++17 -Iinclude test/power/switch_regression.cpp -o /tmp/pro-power-test
/tmp/pro-power-test
```

Build the existing faster-display firmware:

```sh
.venv-build/bin/pio run -e esp32-color-kit-pro-display-test
```

Hardware checks still required:

1. Pull/release while awake: display and backlight turn off and stay off.
2. Pull while asleep: normal boot; holding the switch must not shut it down.
3. Release, then pull/release again: sleeps; repeat several times.
4. Check saved settings after waking and measure idle battery current in sleep.
5. Verify no backlight glow or buzzer activity during sleep.

Implementation uses Espressif's EXT1 active-high wake source:
https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/sleep_modes.html

## USB reconnect and wake diagnostics

The Pro configures HWCDC in Arduino's `initVariant()` hook, before the framework
prints its pre-setup debug report. USB TX waits are disabled and framework debug
output is routed through the same bounded writer. Setting this only in `setup()`
left earlier diagnostics outside the protection. Whether this fixes a particular
USB-connected wake failure still requires a physical sleep/wake test.

On v3, Power Management shows `Charger: reads=... ID=... R08=... R0A=... R07=...`.
`reads=F` means all four I2C reads succeeded; individual bits correspond to those
registers in the same order. The status refreshes every five seconds. Serial logs
record charger status transitions and read failures. Compare before unplugging,
on battery, and after reconnecting without rebooting. These diagnostics do not
change input-current limits, charging parameters, or force input detection.

USB host enumeration and charger input detection are separate. Record screen
responsiveness as well as the icon; a missing icon alone does not prove charging
has stopped.

### USB power gating experiment (Pro v3)

The earlier 25 ms PHY detach/reattach did not restore Mac USB-C reconnect.
Working diagnostics: R08=34, R0A=A0, R00=24, R01=1A, host=1, PHY=00004200.
Failed reconnect: R08=00, R0A=00, unchanged R00/01, one completed PHY cycle,
host=0, PHY=00004200. Changing Mac ports and cable orientation did not recover.
This establishes neither physical VBUS voltage nor a confirmed hardware fault.

The next experiment keeps USB pads and all PHY pulls disabled while charger
VBUS_GD is absent, rather than re-enabling them on battery after 25 ms. The main
loop polls every 200 ms and debounces evidence for 500 ms. A live USB host vetoes
detachment; failed charger reads cancel pending changes and preserve the current
state. A battery-only boot also disables the interface after stable evidence.
When VBUS_GD returns, it restores HWCDC's PHY configuration, preserving driver
queues/locks/interrupts. It does not depend on charging state or source type,
and does not change charger configuration. There are no timed retry pulses.

The schematic connects the USBLC6 protection rail to VBUS. Its steering diodes
provide a possible path from a battery-powered USB data pull-up toward VBUS.
Whether that prevents the Mac from supplying power is an unconfirmed hypothesis.
References:
- https://www.st.com/resource/en/datasheet/usblc6-2.pdf
- https://docs.espressif.com/projects/esp-usb/en/latest/esp32s3/usb_device.html

This charger-based polling experiment is not a claim of USB-compliant VBUS
sensing: VBUS_GD is input qualification, not a direct VBUS measurement, and the
poll/debounce interval is not a fast hardware disconnect detector. Proper VBUS
sensing may require hardware changes. Boot and deep-sleep handling are unchanged.

Power Management shows `USB gate: off=... detach=... attach=... host=... PHY=...`.
On battery, expect off=1 and an increased detach count. After powered reconnect,
expect off=0 and an increased attach count. `Config: reads=3` means the extra
charger REG00/01 reads succeeded. The UI refresh interval is five seconds.

Host regression (battery boot, sustained detach, reconnect, bouncing, I2C errors,
live-host veto, repeated cycles, timestamp wrap):
```sh
c++ -std=c++17 -Wall -Wextra -Werror -Iinclude \
  test/usb_reconnect/regression.cpp -o /tmp/usb-reconnect-test
/tmp/usb-reconnect-test
```

On 2026-12-05, the v3 build and upload passed, and the user confirmed that
USB-C reconnect worked with this power-gating change. The electrical root cause
remains unmeasured. Further hardware validation: boot connected; unplug for at least five seconds;
confirm off=1; reconnect directly to Mac; check charging and serial enumeration.
Repeat with a wall charger and after battery-only boot. The previous USB-connected
wake fix was confirmed by the user and is retained.
