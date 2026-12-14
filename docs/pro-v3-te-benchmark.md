# Pro v3 TE synchronization experiment

Use only the Pro v3 wiring (TE=GPIO5, WR=4, RS=43, CS=44). The regular
`esp32-color-kit-pro-v3` target now enables TE and staged LVGL refreshes.
The standalone measurements below are historical benchmark results, not a
guarantee of tear-free output or 58 Hz rendering in every app.

## Targets

| Target | Purpose |
|---|---|
| `esp32-color-kit-pro-v3-te-benchmark-off` | Standalone moving-pattern benchmark, initially unsynchronized |
| `esp32-color-kit-pro-v3-te-benchmark-on` | Identical benchmark, initially waiting for TE |
| `esp32-color-kit-pro-v3-te` | Compatibility alias for the regular v3 build |
| `esp32-color-kit-pro-v3` | Full Gadget OS with TE and staged refreshes |

Build with `pio run -e <target>`; upload with `pio run -e <target> -t upload`.
Uploading the benchmark replaces the running firmware. It does not initialize
Wi-Fi, mount filesystems, or change saved app/settings data. Restore the regular
v3 or v3-te firmware when finished experimenting. Do not erase flash.

## Hardware procedure

1. Upload either standalone benchmark and open serial at 115200 baud.
2. Check `[Display TE]`: four consecutive pulse intervals between 5 and 50 ms
   are required before waits are enabled. No pulses means wiring/panel output
   needs checking, not evidence that synchronization succeeded.
3. Observe the uninterrupted moving white bar on a plain background. The top
   32 rows label the mode. The benchmark stays in its initial mode by default.
   Send `0`, `1`, or `2` for TE off, TE on, or half-phase. Send `a` to cycle
   through these modes every 15 seconds, and `c` to toggle the checkerboard. Both off/on modes keep the panel TE
   output and ISR enabled so the comparison isolates waiting. All modes use
   the same 40 MHz bus and 32-row DMA buffer. Bar speed is based on elapsed time,
   so a slower frame rate does not slow the animation itself.
   Pattern rows are prepared before waiting and copied into subsequent strips;
   the extra row templates occupy 1,280 bytes. No full framebuffer is allocated.
4. Record `mean_us`, p50/p95/max, transfer time, wait time, timeout count, pulse
   period, and free/largest internal heap. Frame timing excludes the loop's
   one-millisecond yield and serial reporting; it is not measured display FPS.
   A synchronized result is usable only with `requested=1,active=1` and no
   timeouts. Check tearing visually, ideally using slow-motion video.
5. If the signal is valid and the visual result improves, try the full
   `esp32-color-kit-pro-v3-te` target on scrolling, page transitions and Planes.
   This target keeps LVGL's partial rendering but stages strips in PSRAM until the refresh is complete.
   It then waits for TE and transmits the dirty bounding rectangle.
6. If frames take longer than the measured panel period, or tearing persists,
   investigate transfer throughput, panel scan orientation and scan phase.
   Waiting for vertical blank starts a transfer at a known phase; it does not
   make a multi-strip refresh atomic. The benchmark copies subsequent
   strips during the transfer, so its copying cost is also part of the result.

## Hardware results — 2026-12-05

Initial implementation (before row-copy optimization): attached Pro v3,
standalone benchmark, 40 MHz bus, debug build, 32-row strips.
Off/on/off sequence: four windows of 120 frames per phase (1,440 total).
GPIO5 produced stable pulses around 17.23 ms, approximately 58 Hz.

| Mode | Frames | Mean frame time | Mean transfer time | Mean TE wait |
|---|---:|---:|---:|---:|
| Off (both phases combined) | 960 | 35.21 ms | 6.95 ms | 0 ms |
| On | 480 | 50.66 ms | 6.95 ms | 15.49 ms |

There were zero timeouts. Internal free heap remained 315,000 bytes, largest
internal block 258,036 bytes, and free PSRAM 8,384,376 bytes in every window.
Pattern generation accounts for much of the frame time: the test spans multiple
panel scans even though the summed transfers take only about 7 ms. TE waiting
works electrically and adds latency. The user observed clear tearing in one
mode and two lagging regions of the white bar, without an obvious tear, in the
other. Because the modes were not labeled on screen, this observation cannot
yet be attributed conclusively to TE on/off. Neither appearance establishes a
fully coherent frame. Next experiments should reduce inter-strip drawing cost
and check scan phase/orientation, with an on-screen mode label.
These timings exclude the loop yield and serial output, and are not display FPS.

[Raw measurement windows](benchmarks/pro-v3-te-2026-12-05.log).
`active` in these logs means the TE signal is usable; `requested` indicates
whether that window actually waits for TE.

### Revised row-copy benchmark results

The second hardware run uses the labeled 32-row header and copies prepared
pattern rows instead of calculating every pixel between DMA transfers.

| Mode | Recorded frames | Mean frame time | Mean wait |
|---|---:|---:|---:|
| Off | 2,640 | 7.44 ms | 0 ms |
| TE on | 840 | 16.17 ms | 8.73 ms |
| TE + half-period delay | 600 | 20.91 ms | 13.47 ms |

All 4,080 recorded frames had zero timeouts. Internal free heap stayed at
313,072 bytes and free PSRAM at 8,384,376 bytes. The 1,928-byte internal heap
difference from the first experiment matches the small added static buffers
and state; this does not allocate a framebuffer. Transfer time is about 6.49 ms
(448 animated rows instead of the original 480).

TE-on follows approximately one 17.2 ms panel period including the loop yield.
Half-phase occasionally skips a scan: its p95 frame time is about 33.1 ms.
The phase delay is an experiment, not a new recommended default. Visual feedback
is still needed to select the cleanest mode. This optimization is specific to
the synthetic pattern; normal LVGL rendering has not received this speedup.

[Raw revised measurements](benchmarks/pro-v3-te-row-copy-2026-12-05.log).

## Freeze investigation and plain-background revision

The user preferred TE ON, found half-phase worst, reported a strange checkerboard
appearance in both on/off modes, and noticed intermittent freezes in all modes.
The user reported "Looks smooth now" after the plain-background, non-blocking
logging revision was flashed. The exact checkerboard effect is not yet diagnosed.
The revised default pattern is a
plain background with an uninterrupted bar; checkerboard is optional (`c`).
Automatic mode switching is off by default.

The local Arduino HWCDC driver defaults to 100 ms transmit waits and can retry
20 times under host backpressure. The benchmark's periodic `Serial.printf`
could therefore stall animation when the serial reader stopped. The original
frame timings excluded reporting and could miss these pauses. This is a likely
cause, not proof of every observed freeze.

Reporting now formats into a bounded stack buffer, checks queue space, and drops
reports instead of waiting. USB TX timeout is zero and its ring buffer is 1 KB
(to fit one full report). `max_interval_us` records the lifetime maximum between
frame starts, including logging, mode changes, and the loop yield;
`dropped_reports` counts skipped reports. Mode changes may intentionally increase
that maximum. This change applies only to the standalone benchmark.

Hardware validation: 3,240 reported frames, zero TE timeouts, lifetime maximum
frame-start interval 18.004 ms. The host application deliberately stopped reading
for 45 seconds. No reports were dropped in this run, so OS/USB buffering absorbed
the pause; it did not prove behavior with a completely saturated transmit queue.
No long rendering stall occurred during the observation window, and the user
confirmed smooth motion. Both benchmark builds passed.
[Raw measurements](benchmarks/pro-v3-te-nonblocking-2026-12-05.log).

## Failure handling and implementation

`ProDisplayTe` configures ILI9488 command 35h with parameter 00h (vertical
blanking only), captures rising edges on GPIO5, and waits for a fresh edge.
GPIO5 is an input with a weak pull-down. It is never used as panel busy.
Initialization is bounded to 300 ms. Each wait is bounded to at most 50 ms;
three consecutive misses disable waiting and detach the interrupt until reboot.
Invalid/missing signals at startup also disable waiting and detach the interrupt.
No display transaction is held while waiting. The wait polls at 40 us intervals;
This consumes CPU while waiting; application rendering time and power use remain
workload-dependent.

The helper's host regression covers fresh-edge waits, missing/disconnected
signals, implausibly fast pulses, timeout fallback and clock rollover:

```sh
c++ -std=c++17 -Wall -Wextra -Werror -Itest/display_te/stubs -Iinclude \
  test/display_te/regression.cpp -o /tmp/pro-te-test
/tmp/pro-te-test
```

Reference: [ILI9488 datasheet, Tearing Effect Line ON (35h)](https://files.waveshare.com/upload/2/2d/ILI9488_Data_Sheet.pdf).

## Regular v3 rendering integration

LVGL still uses its existing partial draw buffer. Flushes copy RGB565 pixels into
a 320×480 shadow image in PSRAM (307,200 bytes), retaining unchanged pixels. On
the final flush, the dirty bounding rectangle is copied in bands into the existing
internal DMA buffer and sent after one TE wait. No LVGL drawing occurs between
these transfers. Disjoint updates may transmit extra unchanged pixels inside the
bounding rectangle. A rotation clears the shadow and changes its stride before
LVGL redraws the screen.

There is no second internal DMA buffer. If PSRAM allocation fails, the previous
strip path remains available; if TE is missing, bounded fallback still applies.
Staging separates rendering from transmission but cannot guarantee atomic panel
updates for every scan direction, dirty region, or bus load. USB logging already
uses zero transmit timeout in the full Pro firmware.

Host staging regression:
```sh
c++ -std=c++17 -Wall -Wextra -Werror -Iinclude \
  test/display_frame/regression.cpp -o /tmp/pro-frame-test
/tmp/pro-frame-test
```

Integration validation on the attached v3: regular target built and flashed; boot
reported TE enabled with a 17.218 ms pulse period, 307,200 bytes of PSRAM staging,
and the existing 40,960-byte internal DMA draw buffer. Startup completed at the
home launcher. Staging host tests (including AddressSanitizer/UBSan) and the TE
timeout regression passed. Full-app frame rate has not been measured.

## Native-app memory headroom (2026-12-05)

The user reported Planes failing to allocate its 27,624-byte ELF text section
(ret=-12). Live tracing after closing the error screen showed 58,480 bytes free
executable memory but a largest block of only 26,612 bytes. Total free memory
alone therefore did not guarantee that this app could load.

The normal Pro bulk-DMA path now tries 32 rows, then 16, instead of 64 then 32.
At 320 pixels wide this saves 20,480 bytes of internal RAM on the preferred path.
The TE wait and PSRAM frame staging remain unchanged; smaller DMA bands may add
transfer overhead. Loader allocation failures now always report executable and
internal heap totals/largest blocks, even when native tracing is disabled.

Frame-staging and TE host regressions pass; the regular v3 firmware builds.
Hardware validation: after stopping the competing PlatformIO serial monitor,
upload succeeded. Two Planes launches both loaded the 27,624-byte text section
and created the app UI; HTTP requests returned 200. The largest executable
block was 49,140 bytes before the first launch and returned to 49,140 after
closing the app, allowing the second launch. Display smoothness remains a
visual check for the user; these short runs do not establish long-term memory
stability.
