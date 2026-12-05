# Gadget OS

[The ThingPulse Color Kit Grande](https://thingpulse.com/lp/color-kit-offer/en/) is a fun hands-on soldering and programming project for building your own ESP32 touchscreen gadget. Gadget OS is optimized for the Color Kit Grande.

Gadget OS is an LVGL-based application shell for ThingPulse Color Kit devices. It provides a touch-oriented home screen, persistent settings, background network services, and a native SDL simulator for developing the UI without flashing hardware.

The project is under active development. The main launcher contains the bundled apps. All regular builds include Add apps and a separate Installed apps page.

For device setup and everyday operation, see the [User Guide](USER_GUIDE.md).

## Supported targets

| PlatformIO environment | Device | MCU |
| --- | --- | --- |
| `native` | Desktop SDL simulator | Host computer |
| `esp32-color-kit` | ThingPulse Color Kit Grande | ESP32 |
| `esp32-color-kit-pro` | ThingPulse Color Kit Pro | ESP32-S3 |
| `esp32-color-kit-pro-v3` | ThingPulse Color Kit Pro v3 | ESP32-S3 N16R8 |

The regular ESP32 profiles include the app store and signed native app loader.
See [build/upload instructions](experiments/native-app/README.md). The former
`esp32-color-kit-native-app` and `esp32-color-kit-pro-native-app` profiles have
been merged into the regular profiles.

The desktop simulator uses the same **Add apps** screens and **Installed apps**
launcher page. Install and remove actions are simulated offline and persist in
`.pio/simulator-apps.json`; installed apps open their desktop adapters. No ESP32
binaries are downloaded or executed. Delete that file to reset installed apps.
Computer pairing and browser installation remain hardware-only.
Run `python3 scripts/test-native-store-simulator.py` after building `native` to
check install/remove, desktop launching, and persistence across restarts.

## Features

- App-enabled builds separate bundled apps and installed apps into two swipeable launcher pages
- Home Assistant dashboard: configurable pages for lights, switches, sensors, scenes and scripts, with local browser setup and on-demand, filtered entity search
- Weather for multiple saved locations, hourly and daily forecasts, cached results, and pull-to-refresh
- Nearby-aircraft radar, plain-language spotting cards, flight-details dialog, and route enrichment
- Calculator
- Stock watchlist and daily charts, using Yahoo without an API key
- Public transport departures, realtime predictions, favourite stops, and trip details using Transitous
- Wi-Fi, time zone, display, weather, and application settings
- System information page with live heap, PSRAM, LVGL memory, and uptime values
- User-approved, dual-partition OTA updates with stable and prerelease channels
- Automatic Wi-Fi reconnection and NTP synchronization retries
- Optional LVGL performance monitor and serial performance logging
- Native SDL build for faster UI development

Network data currently comes from services including Open-Meteo, adsb.lol, and adsbdb. These integrations do not currently require users to enter subscription API keys, but they remain subject to the respective providers' availability and usage policies.

Screenshots from the native simulator, using illustrative data. Select an image to view it at full size.

| Launcher | Weather | Planes |
| :---: | :---: | :---: |
| <a href="documents/user-guide/screenshots/home.png"><img src="documents/user-guide/screenshots/home.png" alt="Gadget OS Launcher screen" width="200"></a> | <a href="documents/user-guide/screenshots/weather.png"><img src="documents/user-guide/screenshots/weather.png" alt="Gadget OS Weather screen" width="200"></a> | <a href="documents/user-guide/screenshots/planes.png"><img src="documents/user-guide/screenshots/planes.png" alt="Gadget OS Planes screen" width="200"></a> |
| **Transit**<br><a href="documents/user-guide/screenshots/transit.png"><img src="documents/user-guide/screenshots/transit.png" alt="Gadget OS Transit screen" width="200"></a> | **Stocks**<br><a href="documents/user-guide/screenshots/stocks.png"><img src="documents/user-guide/screenshots/stocks.png" alt="Gadget OS Stocks screen" width="200"></a> | **Calculator**<br><a href="documents/user-guide/screenshots/calculator.png"><img src="documents/user-guide/screenshots/calculator.png" alt="Gadget OS Calculator screen" width="200"></a> |
| **Settings**<br><a href="documents/user-guide/screenshots/settings.png"><img src="documents/user-guide/screenshots/settings.png" alt="Gadget OS Settings screen" width="200"></a> | **Dice Score (Labs)**<br><a href="documents/user-guide/screenshots/dice-score.png"><img src="documents/user-guide/screenshots/dice-score.png" alt="Gadget OS Dice Score (Labs) screen" width="200"></a> | **Weather Icons (Labs)**<br><a href="documents/user-guide/screenshots/weather-icons.png"><img src="documents/user-guide/screenshots/weather-icons.png" alt="Gadget OS Weather Icons (Labs) screen" width="200"></a> |

## Prerequisites

- [pioarduino](https://github.com/pioarduino/platform-espressif32) Core 6.2.0 or its VS Code extension
- A C/C++ toolchain supported by PlatformIO
- SDL2 for the native simulator

On macOS with Homebrew:

```bash
brew install sdl2
```

On Debian or Ubuntu:

```bash
sudo apt install libsdl2-dev
```

Install the pinned build CLI (the `pio` and `platformio` commands remain the same):

```bash
python3 -m venv .venv-build
source .venv-build/bin/activate
python -m pip install -r requirements-build.txt
```

On Windows, activate with `.venv-build\Scripts\activate` instead.

Activate this environment in each new terminal before using `pio`. If another
installation (for example, Conda) takes precedence on your PATH, invoke the
project's CLI explicitly:

```bash
.venv-build/bin/pio --version # Must report 6.2.0
.venv-build/bin/pio run -e esp32-color-kit
```

The ESP32 targets pin pioarduino **55.03.312-1**, using Arduino-ESP32 **3.3.12**
and ESP-IDF **5.5.5**. Stock PlatformIO Core 6.1.x cannot build this platform.
Each checkout keeps its toolchains, frameworks and tool Python environment in
**`.pio-core/`**, configured by `core_dir` in `platformio.ini`. This prevents
parallel projects (for example icon256/WLED) from replacing Gadget OS's compiler.
The first build after this change downloads its own tools once; later builds reuse
them. `.pio/` still contains build outputs and per-project libraries. Both are ignored
by Git. Use the project CLI above; do not point standalone app builds at the shared
`~/.platformio/packages` compiler. The documented app commands use `.pio-core`.

An explicitly exported `PLATFORMIO_CORE_DIR`, `PLATFORMIO_PACKAGES_DIR` or
`PLATFORMIO_PLATFORMS_DIR` overrides this isolation. Unset those variables in this
project's terminal unless intentionally using another dedicated cache. After
switching caches, clean the selected firmware target once before rebuilding:

```bash
.venv-build/bin/pio run -e esp32-color-kit -t clean
.venv-build/bin/pio run -e esp32-color-kit
```

CI caches `.pio-core/` under a separate cache key. Existing shared tools are left
untouched so other projects can continue using them.

## Native simulator

Build only:

```bash
pio run -e native
```

Build and start the simulator:

```bash
pio run -e native -t upload
```

You can also start an already-built executable directly:

```bash
.pio/build/native/program
```

Specifying `-e native` means the default environment selected in the VS Code status bar does not need to be changed.

## Color Kit Grande

Connect the device by USB and build and upload with:

```bash
pio run -e esp32-color-kit -t upload
```

Open the serial monitor at 115200 baud:

```bash
pio device monitor -e esp32-color-kit
```

To build without uploading:

```bash
pio run -e esp32-color-kit
```

## Color Kit Pro

For the v3 PCB (schematics supplied November 30, 2026), use:

```sh
pio run -e esp32-color-kit-pro-v3
pio run -e esp32-color-kit-pro-v3 -t upload
```

V3 uses **16 MiB Quad SPI flash and 8 MiB octal PSRAM** (`qio_opi`).
It retains the Pro display data pins, touch interrupt GPIO6, I2C SDA/SCL
GPIO40/41, backlight GPIO39, display reset GPIO38, RD GPIO48 and buzzer GPIO45.
Display WR/RS/CS move to **GPIO4/43/44**; GPIO35–37 are reserved for PSRAM.
GPIO5 is display TE (defined as `PIN_TFT_TE`, not used as panel busy or a
fuel-gauge interrupt). The old GPIO4 button and GPIO5 gauge-interrupt aliases
are disabled. The regular v3 target enables TE synchronization and stages each
LVGL refresh in a 300 KiB PSRAM image before sending the changed region through
the existing DMA buffer. Allocation failure falls back to strip rendering; a
missing TE signal disables waiting. `esp32-color-kit-pro-v3-te` is a compatibility
alias. See [the TE tests and rendering details](docs/pro-v3-te-benchmark.md).

The drawn GPIO1 switch circuit has a 10k pull-up and switches to ground, so
v3 uses **active-low** input and deep-sleep wake. This follows the circuit,
not the conflicting active-high annotation on the sheet; verify on hardware.
The switch's other contact connects directly to the BQ25619 QON input.
The MAX17048 and BQ25619 share the touch I2C bus; this target retains the
fuel-gauge driver and polls charger status at I2C address 0x6A. The launcher
shows a green battery with a lightning bolt while charging, and a blue battery
with a USB symbol when USB power is available but the battery is not charging.
Power Management shows charging completion and QON configuration separately.
This detects usable VBUS, not a passive USB cable or an enumerated USB host.

After I2C initialization, v3 verifies the charger identity and sets REG07
BATFET_RST_EN and BATFET_RST_WVBUS, with readback verification. Charging
current/voltage settings are preserved. Hold the **QON switch direction for
up to 12 seconds** to power-cycle SYS, including with USB attached. A short
press does not reset. QON is wired directly to the PMIC; it is separate from
the GPIO1 sleep/wake contact. If reset still fails, check that QON pin 12 goes
low throughout the hold and that SYS/3V3 drops during reset. Boot logs and the
power page report whether QON reset was enabled. Hardware verification remains
required.

V3 selects only the `esp32-color-kit-pro-v3` OTA manifest entry, never a legacy
Pro image. Until releases publish that entry, install v3 firmware over USB.

The Pro uses an ESP32-S3 N16R2 with **16 MiB flash and 2 MiB Quad SPI PSRAM**.
`partitions_16mb_ota.csv` allocates two 6 MiB firmware slots and a 3.875 MiB
filesystem, plus NVS, OTA metadata and a core-dump partition. OTA is enabled:
the shared release manifest contains separate Grande and Pro firmware entries,
and each build selects only its own target. Missing Pro entries in older release
manifests are rejected rather than falling back to Grande firmware.

Install this OTA-enabled firmware over USB once before using wireless updates.
Subsequent published releases include the Pro image in the OTA manifest. The
experimental display-test build inherits OTA support but updates to the standard
released Pro firmware, not to a separate experimental-driver release channel.

**Migration from the old 4 MiB layout requires a USB upload**, including the
partition table. The filesystem moves, so existing filesystem-backed settings
will not carry over automatically: back up any exportable configuration and
expect to configure the device again. No device is erased or flashed by a build.

Build and upload:

```bash
pio run -e esp32-color-kit-pro -t upload
```

Open the serial monitor:

```bash
pio device monitor -e esp32-color-kit-pro
```

For the opt-in Pro display driver experiment and repeatable before/after benchmark,
see [Color Kit Pro display performance](docs/performance/color-kit-pro-display.md).

## Installable app development

Build and install the current app sources without reflashing Gadget OS:

```bash
pio run -e color-pro-apps -t upload
# Color Kit Grande:
pio run -e color-grande-apps -t upload
```

Connect USB, close the serial monitor, and leave the device at the home screen
with Wi-Fi connected. Your computer must be able to reach the device on the local
network: USB obtains the temporary pairing key; app packages transfer over Wi-Fi.
The device must already run firmware with the SDK required by the selected apps.
For unsigned local builds, first enable **Developer mode** under
**Add apps → Browser installation**, then return home. The command does not
change Developer mode automatically.

Use `--upload-port /dev/cu.YOUR_PORT` (or a Windows COM port) if auto-detection is
ambiguous. Build only by omitting `-t upload`. To iterate on selected apps:

```bash
GADGET_APPS=stocks,system-monitor pio run -e color-pro-apps -t upload
```

`GADGET_APPS` accepts IDs from `experiments/native-app/apps.json`; its default is
all apps. Alternatively set `custom_apps` in the deployment environment. Packages
are written below `.pio/build/<environment>/apps/<chip>/`. Builds are unsigned
unless `GADGET_APP_SIGNING_KEY` points to the private key matching the trusted
public key. App versions come from `apps.json`; local installs can replace the
same version while retaining app settings, caches, and launcher order.

The upload pairs once and checks all selected packages before installing them
sequentially. It stops on the first installation error; apps already updated stay
updated, and the failed app retains its previous package. No firmware or
filesystem image is flashed. Firmware/UI/SDK changes still need the normal
`esp32-color-kit-pro` or `esp32-color-kit` firmware upload.

## First-time setup

Configuration is performed on the device under **Settings**:

1. Open **Wi-Fi**, enter the network credentials, and tap **Connect**.
2. Open the time settings and select the time zone and clock format.
3. Open **Weather** to search for and save one or more locations.
4. Use **Display** to enable the LVGL performance monitor when diagnosing rendering performance.

Preferences save immediately; brightness saves on slider release. Wi-Fi and **Planes → Edit location** use explicit submission. Back on an edited form offers Save, Discard, or Keep editing. The shared keyboard has wider letter keys and release-to-type previews; sliding off a key cancels the press. Settings uses a taller keyboard and a numeric keypad for coordinates.

**Settings → Weather → Weather layout** selects **Detailed** (with hourly forecasts) or **Classic** (the default, a clock-first dashboard with current conditions, four-day forecast, sun times, and a textured moon phase). The choice is saved automatically and applies when opening Weather. Existing explicit choices are preserved after updates; installations without a saved choice use Classic. On first opening Classic, a one-time dialog explains where to find Detailed; dismissing it is remembered. Both layouts support the location carousel. In Classic, tap the daily forecast row (marked **Hourly ›**) to open the upcoming hourly forecast in a scrollable overlay, then tap **Close** to return. The overlay uses the existing hourly data for the selected location, with local times and the configured temperature units. Weather clocks and dates use the selected location’s UTC offset from the forecast response, while retaining the device’s 12/24-hour preference. This offset is cached per location and refreshed with weather data (including seasonal offset changes); offline clocks retain the last known offset. Until the offset is available, the clock shows a placeholder. The device-wide time zone is unchanged. With synchronized time, the moon uses the selected location and current UTC time for its phase and apparent tilt, updating once per minute. The softly shaded icon uses an approximate astronomical model (not a telescope ephemeris); its reference texture does not model lunar libration. Before time synchronization, it falls back to the cached date-based phase without a local tilt. Lunar calculations are adapted from [SunCalc](https://github.com/mourner/suncalc/tree/v1.9.0), under its [BSD license](docs/licenses/SunCalc.txt).

The active weather location is shown on the home screen. Locations can be switched from within the Weather app. Cached weather remains visible when a refresh fails.

Wi-Fi reconnects indefinitely using a bounded backoff. A failed initial NTP synchronization also retries periodically and is attempted immediately after Wi-Fi reconnects.

## Project structure

```text
.app-market/     ESP App Market release configuration
.github/         GitHub Actions workflows
assets/          Source assets
data/            Runtime filesystem data
include/         Public headers
scripts/         Release tooling
src/apps/        LVGL applications
src/services/    Persistent, network, and system services
src/ui/          Shared navigation, status, and icon components
platformio.ini   Build environments and board configuration
```

User-guide screenshots can be regenerated from the native app with:

```bash
./scripts/update-user-guide-screenshots.sh
```

The script uses sanitized fixture data and captures the application framebuffer directly. See [Updating this guide's screenshots](USER_GUIDE.md#updating-this-guides-screenshots) for details.

Generate the real native instructional walkthrough with FFmpeg installed:

```bash
./scripts/update-user-guide-walkthrough.sh
```

This records the live LVGL UI according to
`documents/user-guide/tutorial.json` and writes
`documents/user-guide/video/gadget-os-walkthrough.mp4`. The separate
`update-user-guide-video.sh` command continues to generate the older
screenshot-based `gadget-os-tour.mp4` storyboard. See
[Updating the instructional movie](USER_GUIDE.md#updating-the-instructional-movie)
for the recording and verification details.

Applications register themselves with `APP_REGISTER...` macros, while process-lifetime services use `SERVICE_REGISTER`. UI objects must only be manipulated from the LVGL thread; network work is performed asynchronously and publishes its results back to the UI.

## Creating a GitHub release

The repository creates releases automatically when a semantic-version tag beginning with `v` is pushed.

First commit and push the intended release state:

```bash
git add .
git commit -m "Prepare Gadget OS release"
git push
```

Create and push an annotated tag:

```bash
git tag -a v0.1.4 -m "Gadget OS v0.1.4"
git push origin v0.1.4
```

The **Build and release firmware for ESP App Market** workflow then:

1. Builds the Color Kit Grande and Color Kit Pro firmware.
2. Prepares and validates the ESP App Market manifests.
3. Creates a GitHub release.
4. Uploads the icon, manifests, bootloaders, partition tables, OTA initialization data, and firmware images.

Progress and errors are visible in the repository's **Actions** tab.

Use a suffix for a prerelease:

```bash
git tag -a v0.1.0-beta.1 -m "Gadget OS v0.1.0 beta 1"
git push origin v0.1.0-beta.1
```

Tags containing `-` are marked as prereleases. The workflow's manual **Run workflow** action builds and validates artifacts but intentionally does not publish a release.

If a tag-triggered release fails and no release was published, fix and push the underlying commit, then recreate the tag:

```bash
git tag -d v0.1.0
git push origin :refs/tags/v0.1.0
git tag -a v0.1.0 -m "Gadget OS v0.1.0"
git push origin v0.1.0
```

## ESP App Market flash layout

The release manifests use the flash layout generated by PlatformIO:

| Image | Color Kit Grande | Color Kit Pro |
| --- | ---: | ---: |
| Bootloader | `0x1000` | `0x0` |
| Partition table | `0x8000` | `0x8000` |
| OTA initialization data | `0xe000` | `0xe000` |
| Application firmware | `0x10000` | `0x10000` |

The target-specific release filenames and source paths are defined in [`.app-market/config.json`](.app-market/config.json).

## Troubleshooting

### PlatformIO builds the wrong target

Always provide the environment explicitly, for example:

```bash
pio run -e native
pio run -e esp32-color-kit -t upload
```

### Device is not detected

List available serial ports:

```bash
pio device list
```

Then provide the port explicitly if necessary:

```bash
pio run -e esp32-color-kit -t upload --upload-port /dev/your-device
```

### Network data does not appear

Check the serial monitor for Wi-Fi, DNS, HTTP, TLS, and memory errors. The ESP32 has limited internal RAM, and TLS connections require a sufficiently large contiguous internal allocation even when PSRAM is available.

### Native window does not open

Confirm SDL2 is installed and that PlatformIO links against the correct SDL2 installation. The native executable is located at `.pio/build/native/program` after a successful build.

### Nearby aircraft

Planes opens on a north-up radar centred on the location configured in **Settings → Planes**, with a session-only 25 km radius. Choose 5, 10, 25 or 50 km from the range control (shown in nautical miles with imperial units). Nearby mode filters ground traffic before retaining the nearest 20 aircraft. Tap a radar aircraft or use the footer arrows to select it; the selection stays on that aircraft across refreshes until it leaves the results. The app records the last 20 distinct observed positions for each of up to 20 tracked aircraft, using fixed-size circular buffers (3.75 KiB total, including historical altitude bands). Only the selected aircraft’s fading trail is drawn; switching aircraft reveals its existing history. Changing the radius rescales and clips the existing trail. Departed aircraft histories are reclaimed as slots are needed, and changing the configured location clears all histories. History lives only in memory for the current app session. Aircraft symbols and historical trail segments share five altitude bands: amber below 2,000 m, green below 4,000 m, cyan below 6,000 m, blue below 9,000 m, and violet at 9,000 m or above. Unknown altitude is gray. Thresholds stay fixed when display units change; the mint selection ring remains independent of altitude. Trail segments use the recorded band at their newer endpoint, preserving climbs/descents and existing age fading. A parallel byte array adds just 400 bytes across all trails; no extra network requests or trail segments are introduced. Simulator previews: [metric](docs/previews/planes-altitude-colors.png) and [imperial](docs/previews/planes-altitude-colors-imperial.png). The highlighted card gives a compass direction, distance, and movement relative to your configured location; tap it for full details. Altitude is above sea level, not height above the observer. Missing headings are drawn as dots and do not produce movement claims.

The radar is the only main view. The footer’s Previous/Next arrows cycle through every nearby aircraft (with a selection index), including overlapping radar markers. Available origin/destination airport codes appear on the selected card; missing or partial routes are omitted. Tap the card for an organized flight-details dialog: airline and aircraft name, prominent airport codes with airport names capped at two lines (ellipsis for longer names), a grid of altitude/speed/distance/direction, and secondary registration/ICAO/squawk details. Long content scrolls while **Close** stays visible. Route information is fetched by callsign from ADSBdb on subsequent refreshes (normally every 15 seconds), with up to three uncached lookups per cycle. The selected aircraft gets first priority; selections changed during an active request take priority on the next refresh. Successful routes are cached for six hours, misses for 30 minutes. Routes are not available for every flight. Back returns home. Session range/filter changes never overwrite settings. The footer shows data age or an update error, and empty results offer a larger radius. The radar needs no map tiles, compass sensor, or extra network calls beyond the aircraft feed. The configured location is labelled “You”; it does not track device movement.

## Stock ticker

**Stocks** on the main home screen uses Yahoo's chart endpoint without registration. It supports up to ten saved exchange-specific symbols, quoted currencies, daily price changes, and 5D/1M/1Y daily-close charts. Edit the watchlist directly in the app; line order controls display order. Quotes refresh roughly every five minutes while the app is open, with jitter and backoff. Last-known quotes remain in RAM when offline; only the watchlist persists across reboots. The provider is unofficial and its access, coverage, and delays can change.

`StockDataProvider` separates provider-specific requests/parsing from `StockService` and the LVGL app. A replacement adapter returns normalized quotes/history and supported periods. Switching providers clears the cache and requires explicit symbol remapping by re-saving the watchlist. No Yahoo response fields or HTTP calls are used by the UI. The ESP32 uses its built-in CA bundle for HTTPS and waits for Wi-Fi and synchronized time.

Run `python3 scripts/test-stocks.py` after building native for parser, worker, watchlist, provider-switching, and UI regressions. Actual fixture-rendered screens: [watchlist](docs/previews/stocks-watchlist-native.png), [detail](docs/previews/stocks-detail-native.png), and [editor](docs/previews/stocks-editor-native.png). These screenshots use illustrative prices.

## OTA update checks

OTA-enabled devices check when Wi-Fi first connects after boot, then after each successful check wait 24 hours plus a random 0–15 minutes before checking again. Failed checks retry after 1, 2, 4, 8 minutes and so on, capped at 6 hours, with an additional random 0–30 seconds per retry. A successful check resets the retry delay. A missing release manifest (HTTP 404) retains the existing behavior of treating the feed as having no available update and uses the daily schedule.

Overdue checks wait for Wi-Fi. Automatic checks defer while an update is offered, being installed, or awaiting reboot. Settings still allows manual checks; their results also reset the schedule. Rebooting starts a new boot check. Installation remains user-approved, and device-management reporting is independent of this schedule.

## Device management check-ins

ESP32 builds can report to `https://devices.thingpulse.com/api/v1/check-in` independently of OTA. Both Color Kit Grande and Color Kit Pro are supported, including Pro builds without OTA. The native simulator never reports.

### Enable reporting

Create the `gadget-os` product in ThingPulse Device Management:

```sh
docker compose exec web npm run product -- create gadget-os "Gadget OS"
```

Save the returned key as the firmware repository's GitHub Actions secret **`GADGET_OS_DEVICE_PRODUCT_KEY`**. The release workflow passes it to both builds. For local builds, export the same environment variable before running PlatformIO (use a password manager or a hidden shell prompt rather than recording the value in shell history). Builds without a key compile normally with reporting disabled. An invalid key format fails the build. There is no fallback or built-in production key.

The build script generates a header only inside ignored `.pio/build/<environment>/generated/`; it does not place the key in compiler command-line definitions or source control. The key is nevertheless embedded in the distributed firmware and can be extracted; it permits product-scoped usage reporting, not administrator access. Rotating the backend key requires distributing a firmware build with the new key.

### Scheduling and outages

- The first check-in is scheduled 30–90 seconds after Wi-Fi and NTP synchronization are ready. Certificate verification uses the Arduino/ESP-IDF built-in CA bundle, with no insecure TLS fallback.
- Successful check-ins recur after 24 hours plus up to 15 minutes of jitter. Reboots schedule a new boot check-in; the server deduplicates installation IDs.
- Network failures and server errors retry after 1, 2, 4, 8 minutes, doubling up to six hours, with up to 30 seconds of jitter. The backend's numeric `Retry-After` on HTTP 429/503 can extend that wait (bounded to seven days). Invalid credentials, missing endpoints and rejected payloads wait six hours.
- While Wi-Fi or synchronized time is unavailable, reporting waits without making requests. It does not block startup or the UI. A low-priority FreeRTOS task performs each request with a 5-second connection timeout, an 8-second TLS handshake timeout and an 8-second HTTP read timeout. These are phase timeouts, not a single total deadline.
- Check-ins defer while an OTA check/download or pending update reboot is active. OTA does not depend on check-in success. No error dialogs are shown; serial logs contain status codes and retry timing, never product keys or installation IDs.
- There is no offline event queue. After an outage, a successful check-in updates the current state; the dashboard cannot reconstruct missed days and may temporarily classify unreachable devices as inactive.

Each report contains the product (`gadget-os`), a random UUID v4 installation ID, hardware (`color-kit-grande` or `color-kit-pro`), build version, and selected update channel. It contains no MAC address, Wi-Fi credentials, location or customer identity.

The installation ID is stored once in ESP32 NVS, namespace `gadget-devices`, key `installation`. It survives reboots, OTA and filesystem replacement. A full flash/NVS erase creates a new identity; clearing only filesystem settings does not. If identity persistence fails, reporting is deferred rather than sending transient IDs that would inflate device counts.

Run the deterministic scheduling/UUID tests with `python3 scripts/test-device-management.py`. Hardware network and TLS outage behavior should also be checked on a device before release.

### Pro IPv6/SLAAC diagnostic

The normal Gadget OS firmware uses its original IPv4 connection behaviour.
IPv6 experiments are isolated to the standalone targets below.

Two standalone diagnostic targets use the same Arduino/ESP-IDF stack as Gadget OS:

```sh
pio run -e esp32-color-kit-pro-ipv6-test
pio run -e esp32-color-kit-pro-ipv6-only-test
```

The first allows IPv4 and IPv6. The second creates an ESP-IDF Wi-Fi interface without the DHCPv4 client flag
and leaves IPv4 unassigned, testing an IPv6-only device on an otherwise dual-stack
router. Neither changes router settings. Both read `/config/wifi.json` from the
existing filesystem without formatting it, saving credentials, or printing the
Wi-Fi password.

These targets temporarily replace Gadget OS, have no display UI, and do not run
its apps. Back up the installed firmware before flashing; retain the existing
partition layout and filesystem, and restore the original firmware afterward.
Close other serial monitors before backing up, uploading, or capturing output.

At 115200 baud, status is printed every ten seconds. Send `s` for status and `p`
to test an IPv6 TCP connection to `[2606:4700:4700::1111]:443`, then resolve `one.one.one.one` to IPv6 and
connect to port 443. The first probe isolates routing from DNS. The second uses
DNS learned from the network; no fallback DNS server is injected. Both force
`AF_INET6` and cannot fall back to IPv4. These are TCP tests, not TLS/HTTP tests.

For the IPv6-only target, confirm IPv4 remains `0.0.0.0`, `DHCPv4_enabled=0`, a
non-link-local IPv6 address appears, and both probes pass. A link-local address
alone does not establish SLAAC internet connectivity. Wait at least a minute
for router advertisements before interpreting missing addresses. Failure of an
external probe can also reflect upstream filtering or endpoint availability.

Passing proves the board/SDK and tested network path can work without an IPv4
address. It does not validate Gadget OS's existing connection checks, app
services, HTTPS, reconnect behavior, or a router with IPv4 entirely disabled.
