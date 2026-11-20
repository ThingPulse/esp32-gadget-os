# Native macOS media integration and diagnostics

The Companion integration and standalone diagnostic read the same active Now Playing session that macOS
shows in its media controls, including browser and desktop players. It requires
no browser extension or Spotify account credentials. Enable **Media Remote** in the Companion to send this source to the paired
Gadget. Browser playback uses the same native integration; no extension is needed.

## Build and run

On macOS, with Node.js, Git, CMake, and Xcode Command Line Tools installed:

```sh
cd tools/gadget-companion
npm run media:build
npm run media:probe -- snapshot
open .native-media/capture/preview.html
```

The build fetches [MediaRemote Adapter](https://github.com/ungive/mediaremote-adapter)
at revision `14eed9389241d06e29f7326c19e9ebc6ec8a5f36` and builds its universal
arm64/x86_64 framework locally. Source, BSD-3-Clause license, build output, and
captures stay in the ignored `.native-media/` directory. Build requires network
access; playback diagnostics run locally without network access.

`snapshot` writes a static preview, artwork (when supplied as PNG/JPEG), and JSON
metadata without the large base64 artwork field. An optional output directory
follows `snapshot`. Capture files contain your playback information; they are
not uploaded. Subsequent captures replace the preview and metadata. The preview
embeds the current artwork, so old artwork files cannot appear on an idle capture.

```sh
npm run media:probe -- watch
npm run media:probe -- test-controls
npm run media:probe -- next
npm run media:probe -- previous
```

`watch` prints player, track, artwork-availability, and playback-state changes;
Ctrl-C stops it. Start Spotify Web or YouTube, then start desktop Spotify or Music
to observe source switching. macOS chooses the active session; this is not a list
of every playing app or tab.

`test-controls` briefly changes play/pause, verifies the reported state, restores
the original state, and verifies restoration. If the source/track changes during
the test it fails without deliberately controlling the new track. Commands have
timeouts. A process interruption or player error can prevent restoration; the
terminal reports failures. `next` and `previous` deliberately change the track;
their delivery is not proof that every player supports them.

## Limits and integration path

The helper uses private MediaRemote APIs via Apple's system Perl. This works
around current API restrictions and may break with a macOS update. Run the probe
in a normal user terminal; a restricted sandbox can return `null` even when the
Mac has an active session. No active session and denied access cannot reliably be
distinguished by `get` alone. Artwork may arrive later than the track information.

`src/media-macos.mjs` provides reusable `get()` and guarded `send()` methods. The
source check cannot make command delivery atomic: MediaRemote commands always go
to the system's current player. The Companion bundles the helper outside its ASAR archive, polls it twice per
second, converts artwork to 160×160 RGB565 with aspect ratio preserved, and uses
the existing authenticated firmware transport. Only the helper framework, Perl
launcher, and BSD license are packaged; captures and source checkouts are excluded.
The source follows the system player automatically; the Gadget shows its name
as a label. Public releases still require the
existing signing and notarization workflow.

## Local verification (2026-11-20)

On macOS 26.3.1 (25D771280a), the source build succeeded. A live Chrome session
returned title, artist, album, duration, elapsed time, playing state, and JPEG
artwork. The captured artwork was visually inspected. The pause/resume test
observed both state changes and restored playback. Chrome regenerated its
`contentItemIdentifier` when pausing, so command guards use process and track
metadata instead. Identically named tracks in the same process cannot always be
distinguished, and this remains a prototype guard rather than atomic targeting.

Switching from Chrome to desktop Spotify was also verified: the source changed
to `com.spotify.client`, with track metadata and JPEG artwork. Spotify's
pause/resume test passed and restored playback. Its duration can change precision
between updates (for example, 165 to 165.047 seconds), so duration is excluded
from the track guard. A separate capture is in `.native-media/capture-spotify/`.

Live next/previous behavior has not yet been verified. Unit tests cover command
construction, stale-source rejection, Chrome identifier changes, Spotify duration
precision, idle/invalid responses, and helper errors.

## Companion integration verification

The integrated native source is covered by the Companion suite, including
source changes, stale commands, missing media, RGB565 color conversion, and
stopping while a read is pending. The packaged Electron UI passed enable/disable
and absence of extension setup controls. The native helper bundled in the final
app read live desktop Spotify and delivered a complete 51,200-byte artwork frame
through a simulated Gadget transport. No playback commands were sent by this
integration check. The Gadget UI passed its LVGL render/lifecycle checks and the
updated Media Remote package built for ESP32 and ESP32-S3. A physical Gadget has
not been flashed or tested in this integration step.

To repeat the read-only integration check with active media:

```sh
env -u ELECTRON_RUN_AS_NODE node_modules/electron/dist/Electron.app/Contents/MacOS/Electron desktop/media-live-check.mjs
```

An optional final argument selects the bundled `Contents/Resources/native-media`
directory instead of the development build.

## Artwork loading

The native source marks missing artwork as pending for up to five seconds after
track changes. The playback payload carries `art_loading: 1` during that interval.
Once pixels are available, the Gadget keeps a spinner visible until its image
lookup succeeds, then replaces it with the cover. Missing artwork after the
initial wait and unavailable/stale sessions show the placeholder, without a
spinner. Playback buttons remain usable during artwork loading.

## Lyrics, background information, and timing

Optional online lookups are disabled by default. Enable **Lyrics and song
information** in Companion to share title/artist/album/duration with LRCLIB and
Wikipedia. Requests run asynchronously, time out, respect Retry-After, and
cancel when the track changes. A bounded in-memory cache retains up to 32 tracks
for the current Companion session. No Spotify credentials are used.

LRCLIB matches must agree on normalized title and artist and be within two
seconds of the track duration. Browser media without a matching song does not
trigger background searches. Wikipedia song summaries must mention the artist;
otherwise an exact artist page is tried. This conservative matching can miss
remasters, differently credited collaborations, and music videos. Missing data
never blocks playback. Synced lyrics show previous/current/next lines; plain
lyrics currently show an explicitly labelled excerpt. About shows a short
extract with attribution and a QR source link. Screenshot fixtures use original
fictional lyrics and artist information rather than copyrighted song lyrics.

The helper now requests microsecond timing. Companion preserves fractional
seconds and sends `position_ms` projected to the publication time; the Gadget
adds its local channel residence time before rounding once for display. It
refreshes every 200 ms. The older `position` field remains for compatibility.
This removes the earlier accumulated rounding losses, without a hardcoded
1–2 second offset that would become wrong after pause/seek.
