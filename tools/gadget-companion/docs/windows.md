# Windows companion and Fusion testing

## Build and CI

Use Windows 11, Node.js 24 and the .NET 10 SDK. From `tools/gadget-companion`:

```powershell
npm ci
npm test
npm run make -- --arch=arm64
node scripts/check-windows-native.mjs
$env:GADGET_COMPANION_BINARY = "$PWD/out/Gadget Companion-win32-arm64/Gadget Companion.exe"
npm run test:desktop
```

Use `x64` instead of `arm64` for an Intel/AMD Windows PC. The output is
`out/downloads/Gadget-Companion-windows-arm64.zip` (or `-x64.zip`). The native
helper is self-contained, so the user's Windows installation needs neither
Node nor .NET. Run `npm run media:build` before `npm run desktop` during development.
Use a matching Node architecture when building with `npm run package`.

The existing desktop workflow now has native `windows-2025` x64 and
`windows-11-arm` ARM64 jobs. Both run all Node tests, build the helper and ZIP,
exercise real system counters, and run the packaged Electron UI smoke test.
The UI test isolates preferences and uses fake Gadget/media data; it does not
prove that Spotify, browser playback or a physical Gadget works. Windows ARM
standard runners are available for public repositories; private repositories
need an eligible larger or self-hosted ARM runner.

The macOS signing/notarization and publication job is retained. Windows ZIPs
are CI artifacts only. No Windows signing certificate, installer or updater is
configured yet; setting `GADGET_COMPANION_RELEASE=1` on Windows deliberately
fails rather than producing a supposed public release.

## Windows media implementation

`native/windows` uses Microsoft's
[GlobalSystemMediaTransportControlsSessionManager](https://learn.microsoft.com/en-us/uwp/api/windows.media.control.globalsystemmediatransportcontrolssessionmanager)
to follow the current system player. It reads metadata, thumbnail, supported
controls and the timeline; playing position advances from the timeline's last
update timestamp. It sends commands to the captured session after checking
source/title/artist/album against the displayed track. Applications must publish
system media sessions; not every player or browser tab does.

The helper communicates only through local stdin/stdout. It does not expose an
HTTP port or request Spotify credentials. Artwork, pairing, opt-in song lookups
and device transport use the existing companion pipeline. Spotify/YouTube
source switching and timelines still require real-player testing.

Automatic agent activity-hook installation is not yet supported on Windows.
The UI disables those switches. Codex quota collection supports the official
npm installation or a native `codex.exe`. A running optional agent is not
required for system monitoring or media controls.

For diagnostics from a source checkout, run `npm run media:probe -- snapshot`
while media plays. This writes local metadata and an artwork preview under
`.native-media/capture`. `npm run media:probe -- test-controls` pauses/resumes
the current player and restores its original state when the session stays the same.

## Create a Windows ARM template in Fusion once

1. Install VMware Fusion on an Apple silicon Mac. It is not installed by this
   script. Obtain Windows 11 ARM64 through Fusion's Windows download/setup flow
   or Microsoft's official download, subject to its license/evaluation terms.
2. Create a Windows 11 ARM VM with 4 CPUs, 8 GB RAM and at least 64 GB disk if
   your Mac has sufficient resources. Let Fusion configure Secure Boot, TPM and
   encryption; retain the encryption password. Complete Windows setup and install
   VMware Tools.
3. Apply Windows updates. For a clean end-user test, leave Node/.NET uninstalled.
   Install a browser and optionally Spotify, but do not pair Gadget Companion or
   sign into personal accounts in the reusable template.
4. Shut Windows down completely (not suspend). Keep the template as a
   self-contained `.vmwarevm` bundle with its disks inside, no linked disks,
   snapshots, shared external disks or symlinks. Name it e.g.
   `Windows-ARM-Template.vmwarevm`. Never run it while copying it.

## Spin up a fresh test copy

From `tools/gadget-companion` on the Mac:

```sh
node scripts/fusion-windows.mjs \
  --template "$HOME/Virtual Machines.localized/Windows-ARM-Template.vmwarevm" \
  --destination "$HOME/Virtual Machines.localized/Gadget-Windows-Test-01.vmwarevm"
```

Adjust the paths to your actual bundles. The destination's parent must already
exist. `--dry-run` validates without copying; `--no-start` copies without opening
Fusion. A full copy can take time and disk space. The script never overwrites a
VM, modifies the template, resets an existing installation or circumvents Windows
activation. A fresh copy starts from the template's installed state; it does not
renew an evaluation period.

Fusion opens the copied VM; enter its encryption password and choose **I copied
it** if prompted. Encryption/TPM prompts and Windows first-run interaction remain
in Fusion's UI. This uses Broadcom's supported
[bundle-copy approach](https://knowledge.broadcom.com/external/article?legacyId=1001524),
not generated VMX files or TPM requirement bypasses. Fully unattended ISO
installation is not implemented. Encrypted bundles must still be self-contained;
the script cannot inspect encrypted disk references. It has not been boot-tested
on this Mac because Fusion is not installed.

If a copy fails, the destination is left with `.gadget-copy-incomplete`; do not
boot it. Inspect/remove that incomplete copy manually and choose a new destination.
After a successful test you can delete the test VM in Fusion and make another
copy under a new name. Shut down test VMs before deleting them.

## Test before publishing

- Download the ARM64 artifact from a successful Actions run; extract and launch
  it in the VM. Confirm it works without Node/.NET installed and closes to the
  tray, reopens, quits and starts at login.
- Use bridged networking for the closest LAN discovery test. With NAT, discovery
  broadcasts may not reach the Gadget; try its IP using the manual address form.
- Pair the real Gadget, compare the code, then verify System Monitor: changing
  CPU/RAM, process lists, disk space, networking and reconnect after sleep.
- Enable Media Remote. Test Spotify desktop, Spotify web and YouTube separately:
  title/artwork, play/pause, next, repeated Previous, seeking and track switching.
  Switch between sources and verify a stale command cannot affect another track.
- Test missing artwork, no media session, closing a player and resuming playback.
  Compare progress with the player. Enable lyrics separately and verify non-music
  videos show an unavailable state without inappropriate background results.
- Test firewall refusal, offline Gadget, forgetting/re-pairing and optional Codex
  without a CLI installed. Keep activity-hook switches disabled for this version.

ARM64 VM testing covers the ARM build. The x64 job tests the x64 executable and
system helper; a real x64 Windows tester is still valuable before public release.
