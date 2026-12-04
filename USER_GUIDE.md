# Gadget OS User Guide

This guide covers the initial setup and everyday use of Gadget OS on the ThingPulse Color Kit Grande and Color Kit Pro. Screenshots come from the native simulator, but the controls and layout match the device.

## Getting around

Tap an app icon to open it. Use the arrow at the upper left to return to the previous screen. Lists that extend beyond the display can be moved by dragging vertically.

![Gadget OS home screen](documents/user-guide/screenshots/home.png)

The status bar shows the current time, weather summary when available, and Wi-Fi status. The launcher also shows a battery icon, refreshed every ten seconds: white normally, amber at 20% or below, and red at 10% or below. A gray battery with a question mark means the reading is unavailable (including in the desktop simulator). Grande estimates the level from battery voltage; Pro uses its MAX17048 fuel gauge. On Pro v3, a green battery with a lightning bolt means charging; a blue battery with a USB symbol means USB power is available without active charging. Earlier boards do not report charging. A voltage reading alone cannot reliably detect a disconnected battery while USB is powering the charger. While Gadget OS is trying to connect, the amber Wi-Fi symbol pulses. It becomes steady white when connected and steady gray when disconnected.

The home screen has two pages. Open **Add apps** on the first page to browse and install apps. Swipe horizontally to **Installed apps** to open them. To remove an app, open **Add apps → Installed apps**, select it, and confirm **Remove**. The desktop simulator uses the same screens with offline simulated installations.

## Connect your computer

System Monitor and Agent Dashboard require **Gadget Companion** on your computer;
the app store marks this requirement. ISS works standalone.

The first time you open a companion app on an unpaired Gadget, it shows a setup
screen with a QR code and download address. Install and open the macOS companion,
then tap **Pair computer** on the Gadget. Click **Find my Gadget** on the Mac,
choose the device, and confirm the matching code on the Gadget. One pairing
works for both apps. You can also start setup from **Add apps → Pair computer**.

The companion stays in the Mac’s menu bar when you close its window. System
Monitor needs no extra account. Agent Dashboard is optional and checks for a signed-in
Codex CLI. If updates stop, make sure the computer is awake, the companion is
running, and both devices are on the same Wi-Fi.

## Initial setup

Open **Settings** from the home screen. The setup areas are collected on one page:

![Settings overview](documents/user-guide/screenshots/settings.png)

### Language

The interface supports English and German. In **Settings → Language / Sprache**, select **Deutsch**. The app returns to the home screen in the selected language without restarting the device. The selection survives restarts. Use the same control to return to English. Language is independent of timezone, units and the 12/24-hour clock setting. Provider-supplied place names, company names, symbols and release notes are not translated.

### 1. Connect to Wi-Fi

Open **Settings → Wi-Fi**.

![Wi-Fi settings](documents/user-guide/screenshots/wifi.png)

1. Tap **Scan networks**. A moving line under the header indicates that scanning is in progress.
2. Tap the desired network in the result list. Its SSID is filled in automatically.
3. Enter the network password.
4. Tap **Connect**.

Each result shows its signal strength in dBm and whether it is secured or open. Duplicate SSIDs are collapsed into one entry, and up to ten networks are displayed. You can still tap **SSID** and enter a network name manually when a hidden network is not listed.

The on-screen keyboard uses wider letter keys and a taller layout in Settings. A larger key preview appears while you hold a letter; it is entered when you release. If you hit the wrong key, slide off it before lifting your finger to cancel, then tap the intended key. Letters do not repeat while held; Backspace does. Use **Scan networks** to avoid typing the SSID, and the numeric keypad for coordinates.

Connection may take several seconds. If the network is temporarily unavailable, Gadget OS keeps retrying with increasing delays rather than giving up permanently.

### 2. Set the time zone

Open **Settings → Time**.

![Time settings](documents/user-guide/screenshots/time.png)

1. Select the geographic region.
2. Select the matching time zone.
3. Choose whether to use the 24-hour clock.
4. Return using Back. Selections are saved automatically.

The clock is synchronized over the internet after Wi-Fi connects. Failed synchronization attempts are retried automatically.

### 3. Add weather locations

Open **Settings → Weather**.

![Weather location settings](documents/user-guide/screenshots/weather-locations.png)

To add a location:

1. Tap the search field under **Add a location**.
2. Enter a city or postal code.
3. Tap **Search** and wait for the progress indicator.
4. Select the correct result.

The selected result is added immediately. Weather locations and the active selection are saved automatically, so this screen does not require a separate Save button.

Tap a saved location to make it active. The check mark identifies the active location. Use the trash button to remove a location. The metric switch controls Celsius and metric measurements for weather data.

### 4. Adjust the display

Open **Settings → Display**.

![Display settings](documents/user-guide/screenshots/display.png)

Use this page to adjust brightness and screen rotation. **Show FPS monitor** enables LVGL's performance overlay and related serial performance logging; it is primarily intended for diagnostics.

Display changes save automatically: brightness saves when you release the slider; rotation and FPS save when selected. Ordinary preferences throughout Settings save immediately and briefly show **Saved**. Wi-Fi and location forms use **Connect** or **Save**. Back on an edited form offers **Save**, **Discard**, or **Keep editing**; invalid input or a failed save keeps the form open.

## Using Weather

Open **Weather** from the home screen.

![Weather app](documents/user-guide/screenshots/weather.png)

The screen contains:

- Current conditions, temperature, precipitation, humidity, pressure, and wind
- Hourly forecast
- Multi-day forecast
- Wind information further down the page

Use the large left and right buttons beside the location name to switch between saved locations. The selected location also supplies the weather summary on the home screen.

To refresh, drag the weather page downward from the top and release it. A thin progress indicator appears under the header while data is loading. Network work runs in the background, so the interface should remain responsive.

If a refresh fails, Gadget OS retains the last successfully downloaded forecast instead of replacing it with an empty screen.

## Calculator

Open **Calculator** from the home screen. Tap the numeric and operation keys as on a conventional calculator, and use the back arrow to return home.

## Planes — experimental

Open **Planes** from the home screen. Under **Settings → Planes**, units and **Hide planes on ground** save immediately. Use **Edit location** to enter coordinates and range, then tap **Save**. The north-up radar shows airborne aircraft; use the range control to choose 5, 10, 25 or 50 km (shown in nautical miles with imperial units).

In the installable Planes app, **Setup → Animate aircraft (estimated) → On/Off**
controls smooth movement (on by default). Tap **Save** to keep the preference.
With animation off, markers show the latest reported positions without prediction.
Animation uses reported ground speed and track, blending small position and heading
corrections over four seconds. Prediction stops 45 seconds after the observation
(or receipt when observation timing is unavailable). Repeated/older fixes do not
extend it. Missing speed/track leaves a stationary marker; large corrections reset
to the new fix. Trails and aircraft details retain reported data. This is an
estimated visual position, not live tracking or a navigation aid.


Tap an aircraft or use the footer arrows to select it. The mint ring marks the selected aircraft, whose recent trail is shown on the radar. Tap the featured card for aircraft, route, registration, altitude, speed and direction details when available.

Aircraft symbols and trail segments use altitude colors:

| Color | Reported altitude |
| --- | --- |
| Amber | Below 2,000 m |
| Green | 2,000–under 4,000 m |
| Cyan | 4,000–under 6,000 m |
| Blue | 6,000–under 9,000 m |
| Violet | 9,000 m and above |
| Gray | Altitude unavailable |

Colors use the same physical thresholds in imperial mode; changing units does not change colors. Altitude is above sea level, not height above your location. Each trail segment keeps the altitude color recorded at its newer endpoint, and older segments fade. This shows climbs and descents without recoloring the whole trail to the current altitude. Only the selected aircraft's trail is drawn.

Aircraft and route information depend on external providers. Saved positions remain visible if a refresh fails. Coloring itself adds no network requests.

## Where is the ISS?

Open **ISS** to see when the International Space Station will pass your location.
The app uses your active Weather location, falling back to the Planes location.
Tap the location name to open Weather location settings.

![Next visible ISS pass](documents/user-guide/screenshots/iss-next.png)

**Next pass** shows the countdown, rise/set compass directions, maximum elevation
and predicted visible duration. During a pass it switches to a time-progress view
and counts down the visible window. The compass is north-up; it is not a live
position measurement. Clear skies and an unobstructed view are still needed.

![ISS pass in progress](documents/user-guide/screenshots/iss-active.png)

Use **Passes** to browse predictions, with **Visible** selected by default.
**All** also shows passes in daylight or Earth's shadow. Tap a pass for details.
Times use your device's timezone and clock-format settings.

![Upcoming ISS passes](documents/user-guide/screenshots/iss-passes.png)

Predictions are saved for reopening the app and refreshed every 30 minutes while
open. Use the refresh button for a manual update; requests have a short cooldown.
Offline or old predictions are labelled. Data is provided by
[Pollux Labs ISS Pass API](https://iss-api.polluxlabs.io/).

## System information

Open **Settings → System** to inspect the software build and current memory usage.

![System information](documents/user-guide/screenshots/system.png)

The memory and uptime values refresh once per second while the page is visible. The device build also reports internal heap health, PSRAM, firmware size, and flash capacity. This information is useful when diagnosing TLS failures or low-memory behavior.

## Transit

Open **Transit** on the main home screen. Tap **Find a stop**, enter a station or stop name, then tap **Search**. Tap a result to save it. Up to eight favourite stops are stored across restarts. Use **Stops** to select or remove favourites, or swipe horizontally on the departures board to switch between them.

The board shows upcoming departures, destinations, platforms, countdowns, cancellations, and live delays where the operator provides them. Tap a departure for its route stops. All clock times use the device timezone, including stops abroad. Predictions and coverage vary by operator; scheduled times are labelled separately from live predictions.

Departures refresh every two minutes while the app is open. Tap the refresh icon for a manual update (30-second cooldown). The header spinner indicates pending requests. Requests pause outside the app, respect request spacing and retry backoff, and keep cached departures after a failed refresh. Cached data does not survive a restart.

Transit uses [Transitous](https://transitous.org/api/) without a user API key. The public service is for non-commercial use; commercial distribution requires an arrangement with its operators or an alternative deployment. Attribution and the data-source link are available under **Transitous / Sources** in the app.

Developers: after `pio run -e native`, run `python scripts/test-transit.py` for offline parser, persistence, worker, and UI regressions. Set `TRANSIT_PREVIEW_DIR` to an existing directory to save 320×480 screen captures. The native-only `GADGET_OS_TRANSIT_FIXTURE_DIR` override reads `search.json`, `board.json`, and `trip.json` instead of making network requests.

## Stocks

Open **Stocks** from the main home screen for an international stock watchlist. No registration or API key is needed. It starts with Apple (`AAPL`), Nestle (`NESN.SW`), Toyota (`7203.T`), SAP (`SAP.DE`), and Vodafone (`VOD.L`). Yahoo availability and coverage can change.

Tap **Edit watchlist** to enter up to ten symbols, one per line. Add or remove lines to change the list, or reorder the lines to reorder the watchlist, then tap **Save**. Use the exchange-specific Yahoo symbol for non-US listings. Invalid or unavailable symbols show an error rather than a zero price.

Tap a row to open its price, change from the previous trading session's close, and daily-close chart. The chart uses a shaded area and a smooth line between daily closes, preserving the recorded highs/lows and gaps in missing data. Choose **5D**, **1M**, or **1Y**; use the arrows or swipe horizontally to switch stocks. The back arrow returns to the list, then to the launcher. Longer watchlists scroll vertically.

Prices keep their quoted currency: `GBp`, for example, means British pence, not pounds. Quote timestamps are shown in UTC. Prices may be delayed; they are not guaranteed live quotes. Cached values are marked when a refresh fails or becomes overdue. Quotes refresh approximately every five minutes while Stocks is open, with retries after failures; polling pauses when you leave. The watchlist survives restarts, but quote/chart caches are kept only in memory, so a restarted device needs a connection to obtain prices.

To refresh Stocks manually, pull down from the top of the watchlist and release, or tap **Refresh** on a stock’s detail screen. Requests run in the background and wait for connectivity when offline. An animated blue line beneath the header indicates an active request. Quotes fetched in the last 30 seconds are not requested again. Manual refresh respects request pacing and provider retry delays; a failed request keeps the cached quote.

## Software updates

After Wi-Fi first connects following a restart, Gadget OS checks in the background
for a newer version. Successful checks repeat after 24 hours plus up to 15 minutes
of random delay. Failed checks retry with increasing delays, starting at one minute
and reaching six hours, plus up to 30 seconds of random delay. Checks wait for Wi-Fi
and pause while an update is offered or being installed.

When a newer version is available, a dialog lets you install it, ignore that exact
version, or close the dialog. Closing allows it to be offered on a later check;
ignoring prevents that version from being offered automatically again.

Tap **What's new** before installation to display a QR code for the illustrated
changes-since-v0.1.3 page on GitHub. Scan it with your phone for illustrated changes grouped by app,
with English and German pages. The post-installation confirmation also displays
the QR code. Older firmware retains its existing pre-installation dialog until
it has been updated. [Changes since v0.1.3](docs/releases/since-v0.1.3.en.md).

Open **Settings → Software Update** to check manually. Stable updates are used
by default. Enable **Include prereleases** only if you want to test unfinished
versions. Installation downloads into the inactive firmware partition, verifies
the published SHA-256 digest, activates it, and restarts the device. Keep the
device powered throughout installation.

## Troubleshooting

### Wi-Fi never connects

- Reopen **Settings → Wi-Fi** and verify the SSID and password.
- Move the device closer to the access point.
- Watch whether the Wi-Fi icon changes from pulsing amber to steady white.
- Gadget OS retries automatically, so a router that returns online later should reconnect without a reboot.

### The clock shows `--:--`

The clock remains unset until Wi-Fi is connected and an NTP server can be reached. Check the Wi-Fi icon and allow another synchronization retry.

### Weather does not update

- Confirm that a location is selected under **Settings → Weather**.
- Confirm Wi-Fi is connected.
- Pull down on the Weather page to retry.
- Previously downloaded information remains visible during temporary failures.

### An app becomes slow or fails to connect

Open **Settings → System** and inspect the free internal heap and largest free allocation. TLS connections need a sufficiently large contiguous internal-memory block even if the device has free PSRAM.

For developer-oriented build, serial-monitor, and release instructions, see the main [README](README.md).

## Updating this guide's screenshots

The screenshots are generated from real native-app screens using sanitized fixture data. They do not contain local Wi-Fi credentials or depend on mouse-coordinate automation.

Install the native prerequisites described in the [README](README.md), then run from the repository root:

```bash
./scripts/update-user-guide-screenshots.sh
```

Pass `de` to generate the German screenshots under `documents/user-guide/screenshots/de` without replacing the English images:

```bash
./scripts/update-user-guide-screenshots.sh de
```

Translations are maintained in `translations/de.json`, keyed by the original English text. Run `python3 scripts/generate-translations.py` after editing the catalogue; it validates printf placeholders and generates the firmware table. Unknown messages fall back to English. The small German fallback fonts are checked in; `scripts/generate-language-fonts.sh` regenerates them using the existing Montserrat source and `lv_font_conv`. After building native, `python3 scripts/test-i18n.py` verifies both languages, the Settings selector, persisted preferences and German glyph coverage.

The script:

1. Builds the `native` PlatformIO environment.
2. Opens every app's main screen (including Lab apps), the home screen, and the documented settings screens using a temporary copy of `documents/user-guide-fixture` and offline demo providers.
3. Captures the exact 320×480 framebuffer as a temporary PPM file.
4. Converts it to PNG using the included Node.js converter.
5. Replaces the images under `documents/user-guide/screenshots`.

The app images are `weather.png`, `planes.png`, `transit.png`, `stocks.png`, `calculator.png`, `settings.png`, `dice-score.png`, and `weather-icons.png`. Transit departures are generated relative to capture time so they remain visible on subsequent runs. These are illustrative data, not live travel or market information. The checked-in fixture settings are left unchanged.

Requirements for screenshot generation are PlatformIO, SDL2, Node.js, Python 3, and a graphical session in which the SDL simulator can start. Update the route list in `scripts/update-user-guide-screenshots.sh` when adding another documented screen.

## Updating the instructional movie

The real instructional walkthrough is recorded directly from the running native
LVGL application. On macOS with FFmpeg installed, regenerate it with:

```bash
./scripts/update-user-guide-walkthrough.sh
```

The command builds `native`, starts from a disposable copy of the sanitized
fixture, executes `documents/user-guide/tutorial.json`, streams the 320×480
framebuffer to FFmpeg at 30 FPS, and writes
`documents/user-guide/video/gadget-os-walkthrough.mp4` (640×960 H.264). It also
prints an `ffprobe` summary and creates a representative-frame contact sheet in
the ignored `documents/user-guide/video/.build/` directory. Edit the JSON
timeline to maintain chapters, semantic taps and text entry, waits, and gestures.

The older screenshot-based storyboard remains a separate artifact. Regenerate
that storyboard only with:

```bash
./scripts/update-user-guide-video.sh
```

It writes `documents/user-guide/video/gadget-os-tour.mp4`; it is not the native
animated walkthrough.

### Enclosure and hand video proof of concept

After building the native target, create a six-second Home → Labs demonstration:

```bash
python3 scripts/create-enclosure-demo.py \
  --background '/path/to/Tutorial_00_00_00_00.jpg' \
  --hand '/path/to/naked hand gestures finger 1 click 4k.mov'
```

Requires FFmpeg on `PATH` and Python Pillow. The output is
`documents/user-guide/video/enclosure-swipe-demo.mp4` (1920×1080, 30 FPS).
The script is calibrated to these two source assets: it replaces the screen in
the enclosure photograph, plays the hand's approach, holds frame 23 during the
swipe, then plays its release. `--hand-scale` adjusts the hand size (default 1.5, calibrated against the hand/device reference photo).
The default `--hand-treatment natural` feathers the alpha edge inward and adds a
restrained soft shadow, while preserving skin detail. Use `--hand-treatment original`
for the previous appearance. `--reuse-recording video/.build/<scene>/` reuses that
scene's native video, touch trace, and timeline without running the emulator; pass
the matching `--sequence` as well. `--preview-seconds 5` limits compositing to a short
preview. These options allow visual comparisons from identical source frames.
Source media stays outside the repository. Intermediate video, previews, and
fixture copies go into the ignored `video/.build/<output-stem>/` directory.

All seven sequences support `--language en` (default) and `--language de`. This sets
the emulator language and translates semantic button taps using the firmware's
translation catalogue, including **Rechner**, **Installieren**, **Schließen**, and
the **1J** stock-chart period. Launcher apps are selected by their translated
labels so changes to the launcher order do not open the wrong app.

For example, generate the German Weather scene with the same hand and background:

```bash
python3 scripts/create-enclosure-demo.py --sequence weather --language de \
  --background documents/user-guide/video/assets/cozy-enclosure.png \
  --hand '/path/to/naked hand gestures finger 1 click 4k.mov' \
  --output documents/user-guide/video/de/weather-tour-cozy.mp4
```

Use a separate output path per scene/language. Without `--output`, German writes
`documents/user-guide/video/de/enclosure-swipe-demo.mp4`; the English default stays
unchanged. With `--reuse-recording`, the selected language must match the recorded
language: an English recording cannot be translated during compositing. Older
recordings without language metadata are treated as English. Rerecord them with
`--language de` to get German footage. Language selection affects only the copied
video fixtures, not your device or normal simulator settings.

For future compositors, `GADGET_OS_VIDEO_TOUCH_PATH` records a CSV with one
`frame,x,y,pressed` row per encoded native video frame. Coordinates use the
320×480 device screen. `GADGET_OS_HIDE_TOUCH_DOT=1` suppresses the tutorial's
yellow touch marker when an external hand overlay represents the touch instead.
These options apply only to the native recorder; existing tutorial videos retain
their original behavior unless the options are set.

Use `--sequence weather` to record Home → Weather → another location → hourly
forecast dialog → close dialog → Home. For example:

```bash
python3 scripts/create-enclosure-demo.py --sequence weather \
  --background documents/user-guide/video/assets/cozy-enclosure.png \
  --hand '/path/to/naked hand gestures finger 1 click 4k.mov' \
  --output documents/user-guide/video/weather-tour-cozy.mp4
```

This sequence uses the classic Weather layout and sanitized Zurich/New York
fixtures. The compositor detects each separate tap or swipe in the native touch
trace and plays an approach/contact/release animation for each. Intermediate
files and review frames are stored under `video/.build/<output-stem>/`.

Use `--sequence planes` for Home → Planes → mature trails → another aircraft →
route details → close details → Home. This scene enables moving, airborne demo
aircraft with known routes. A native `planes_warmup` action pauses video capture
(and its touch trace) while the app continues polling. Capture resumes only when
at least two visible aircraft all have routes and at least 12 recorded trail
points; the run fails after 30 seconds if that condition is not reached. The
waiting time is omitted from the output. `GADGET_OS_PLANES_MOVING_FIXTURE=1` is
native-only and takes effect only with a tutorial; real-device polling is
unchanged.

```bash
python3 scripts/create-enclosure-demo.py --sequence planes \
  --background documents/user-guide/video/assets/cozy-enclosure.png \
  --hand '/path/to/naked hand gestures finger 1 click 4k.mov' \
  --output documents/user-guide/video/planes-tour-cozy.mp4
```

Use `--sequence stocks` for Home → Stocks → AAPL → next symbol → 1M → 1Y →
watchlist → Home. The scene shows stock details and chart periods without editing the watchlist.
`GADGET_OS_STOCK_FIXTURE=1`, together with a tutorial, enables illustrative
native-only quotes labelled "Demo quotes" and distinct histories for each period.
Yahoo requests and device firmware behavior are unchanged.

```bash
python3 scripts/create-enclosure-demo.py --sequence stocks \
  --background documents/user-guide/video/assets/cozy-enclosure.png \
  --hand '/path/to/naked hand gestures finger 1 click 4k.mov' \
  --output documents/user-guide/video/stocks-tour-cozy.mp4
```

Use `--sequence calculator` for Home → Calculator → `42 * 3.141` → `=` →
`131.922` → Home. Each key is tapped individually, with a pause to read the result.

```bash
python3 scripts/create-enclosure-demo.py --sequence calculator \
  --background documents/user-guide/video/assets/cozy-enclosure.png \
  --hand '/path/to/naked hand gestures finger 1 click 4k.mov' \
  --output documents/user-guide/video/calculator-tour-cozy.mp4
```

Use `--sequence ota` to demonstrate the existing update dialog, Install button,
0–100% progress, a simulated restart with the standard boot splash, and the
"Update installed" confirmation. The example version is `1.0.0-demo`.
`GADGET_OS_OTA_FIXTURE=1` is honored only in a native tutorial: it performs no
network download, firmware write, or real restart. The dialog actions still use
the normal UI, while tutorial actions advance the simulated service state.

```bash
python3 scripts/create-enclosure-demo.py --sequence ota \
  --background documents/user-guide/video/assets/cozy-enclosure.png \
  --hand '/path/to/naked hand gestures finger 1 click 4k.mov' \
  --output documents/user-guide/video/ota-tour-cozy.mp4
```

Use `--sequence transit` for Home → Transit → departures → Winterthur departure
and route details → departures → Home. It uses illustrative Zürich HB departures
with realtime indicators, a delayed service, and a timetable-only service. The
three-stop route is a demo, not a live timetable. Fixture timestamps are refreshed
on each recording, and the scene makes no Transitous requests.

```bash
python3 scripts/create-enclosure-demo.py --sequence transit --language de \
  --background documents/user-guide/video/assets/cozy-enclosure.png \
  --hand '/path/to/naked hand gestures finger 1 click 4k.mov' \
  --output documents/user-guide/video/de/transit-tour-cozy.mp4
```

Use `--language en` and `--output documents/user-guide/video/transit-tour-cozy.mp4`
for the English version.

## Home Assistant

For device and browser screenshots, see the
[illustrated QR-code setup walkthrough](docs/releases/since-v0.1.3.en.md#set-up-home-assistant-with-your-phone-or-browser).

Open **Home Assistant** on the main launcher page. This app connects directly to
an existing Home Assistant installation; no ThingPulse backend or MQTT broker is
required.

1. Tap **Configure**. Keep the setup screen open and scan its QR code with a phone
   on the same trusted Wi-Fi network. You can also open the complete displayed
   address in a browser, including `#` and the pairing code. The address remains
   complete after opening, so you can copy it from your phone to another browser.
   If the link expires, paste the new device setup link into the pairing form;
   edits remain in the current tab. The device listens on port **8080** during setup only.
2. Enter the Home Assistant base address, for example
   `http://homeassistant.local:8123`, and a long-lived access token created in the
   Home Assistant user profile. A dedicated user is recommended. For HTTPS, public
   certificates are verified; private certificate authorities need their PEM root
   certificate in the advanced field. TLS verification is never disabled.
3. Choose **Save connection & continue**. The entity picker starts with **Lights**
   selected and does not load anything until you tap **Search**. Choose a type and,
   optionally, enter a name or entity ID. **All supported types** is an explicit
   option. Results arrive in batches of 25; use **Load more** for the next batch.
   Tap **Add** to include an entity on the chosen page. **Added** marks existing
   selections, and the slot count shows the seven-entity page limit. **Hide unavailable entities** is on by default and excludes unavailable and unknown states before loading results. Uncheck it to find those entities; existing layout selections are preserved. Remove selections
   under **Pages**. Search and page navigation preserve your selections.
   Results are cached in this browser tab (up to 40 batches); use **Refresh results**
   to update them. Home Assistant filters the search and returns only IDs, names,
   and availability, so large state payloads never need to cross the device.
   This discovery uses Home Assistant's template API, which requires an administrator
   token. With a non-administrator account, use **Add by entity ID** instead; regular
   polling and controls still use the account's existing entity permissions. The app
   does not fall back to downloading all states when discovery is denied.
4. Under **Arrange pages**, create up to four pages, rename them, drag tiles into
   order (or use the arrows), and edit tile names and icons. Pages are custom groups;
   Home Assistant room assignments are not imported. Export/import saves the layout
   only, without the server address or credentials.
5. **Save to device**, then tap **Done** on the device. The dashboard refreshes
   automatically. Each page holds up to seven entities. Swipe or use the arrows at the bottom to change pages; the arrows and page count are hidden when there is only one page. Tap a light tile to turn it on or off. Its colour changes immediately and a
   small spinner remains until Home Assistant confirms the state. Repeat taps on
   that lamp are ignored while pending; other controls queue normally. If the
   request fails or is not confirmed within 30 seconds, the tile returns to the
   last confirmed state and briefly shows an error. Tap its right-hand chevron to open
   details with power, supported brightness/colour-temperature controls, and colour swatches for colour-capable lights. Scroll the details to reach all controls. Device rows use small icons and scroll long names so the full name can be read. Switches
   toggle directly; scenes and scripts activate directly. Sensors open a read-only
   detail view.

The Labs version polls configured entities in the background every five seconds
**after the previous poll completes**, while the app is open. Commands trigger a
refresh after completion. This is polling, not WebSocket push. Unavailable or stale
connections disable controls; failed commands are never retried automatically.
Light colour selection, climate, covers, media controls and arbitrary dashboard
cards are not supported yet. The device interface supports English and German;
this initial browser setup page is in English.

The setup link contains a random session key. The server closes when you leave
setup or after ten minutes without authenticated activity. Keep the link private.
The local setup page uses HTTP, so use trusted Wi-Fi; do not forward port 8080 to
the internet. The Home Assistant token is stored in the device's configuration
filesystem (not encrypted), is not returned to the browser and is excluded from
layout exports. An empty token field preserves the existing token only when the
server address is unchanged. Revoking that token in Home Assistant disables access.

Configuration is stored in `/config/home-assistant.json`. On the native emulator,
the setup page binds to `127.0.0.1:8080`, so use a browser on the same computer.
To regenerate the embedded page after editing its source, run
`python3 scripts/generate-home-setup.py`. After a native build,
`python3 scripts/test-home-assistant.py` (with Jinja2 from `requirements-build.txt` installed in that Python environment) tests against a local fake Home Assistant;
it does not use real credentials or operate real devices.

Agent Dashboard also shows live **Activity** for Codex and Claude Code. Enable
activity for each agent in Gadget Companion, then review the hooks in your agent
(`/hooks`; Codex also offers Settings → Hooks) and start a new turn. Tap a session
for details. Amber status means it needs your attention; approve requests on your
computer. The **Usage** tab keeps the allowance cards and history. Activity needs
updated Gadget OS firmware and Agent Dashboard 0.6.0. Older installations may
still show the name Agent Usage.

The Mac companion's **Task history** keeps individual turns across restarts,
including project, provider, start time, duration and outcome. Expand a task to
see attributable **reported tokens**, when available. Codex reports input and
output tokens, with cached input and reasoning output included in those totals.
Missing usage is shown as **Not reported**, including Claude Code usage; task
allowance consumption is not estimated. The Gadget shows reported tokens in task
details after updating its firmware and Agent Dashboard app.

History starts with newly observed tasks and retains the latest 500 turns per
session on your Mac. To enable the new Codex usage hooks after updating the
companion, turn **Codex activity** off and on, then review and trust the updated
hooks in `/hooks`. This requires a Codex version supporting model-request hooks.

Agent Dashboard **0.7.0** and System Monitor **0.2.0** use app-owned companion data
channels. Install firmware supporting **SDK 1.7** once before installing these
versions. Later additions to their data payloads can be delivered as companion
and app updates without a firmware update. Older installed app versions continue
to work on the new firmware. See [companion data channels](docs/companion-channels.md)
for the transport contract and compatibility details.

### Battery and power saving

Open **Settings → System → Battery & power** for live battery readings (updated
about every five seconds). Grande shows battery voltage, divider output voltage,
and an approximate charge level. Pro adds the MAX17048's estimated level-change
rate, hibernation state, alert settings, recorded alerts, and gauge version/ID.
Recorded alerts can reflect earlier events. Pro v3 additionally reports USB-C
power and charger state using the BQ25619; older boards do not. None reports
measured current, temperature, capacity, or remaining runtime. USB detection
means usable power, not merely an attached cable.

On Pro v3, hold the QON switch direction for up to 12 seconds to perform a
hardware power reset. Firmware enables this with USB attached as well. The
power page reports whether that configuration is active. The GPIO1 sleep/wake
switch contact is separate from QON; a short QON press does not reset.

On Pro, **Battery details** also shows raw MAX17048 register words as
`address: separate / burst` (hexadecimal), plus the uncapped gauge percentage.
`ERR` means that transaction failed. Normal readings now use separate two-byte
register reads; the previous burst reads run only on this page for comparison.
The samples are sequential, so changing voltage/SOC values may differ slightly.
The same diagnostics are printed over USB serial with a `[Battery]` prefix every
five seconds while the page is active. No gauge reset or configuration write is
performed. An unexpected version produces a warning; successful I2C transactions
alone do not prove that the returned values are reliable.

Power saving is off by default. Enable it to select an inactivity timeout before
dimming, the dimmed brightness, and an **additional** delay after dimming before
deep sleep. Choose **Never** for sleep to use dimming alone. Dimmed brightness
never exceeds normal display brightness. The first touch restores brightness
without activating a control. Changes save automatically and reset the idle timer.
Timers also apply while USB is connected, including on Pro v3.
Firmware updates and app installations prevent automatic sleep.

Deep sleep disconnects Wi-Fi and loses unsaved app state. On Pro, pull the power
switch down to wake. On Grande, press Reset or power-cycle the device; touchscreen
wake is intentionally disabled. Wake boots Gadget OS normally. The desktop
simulator does not enter hardware deep sleep.
