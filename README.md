# ours-blanc OS

A single-purpose music operating system for the **Microsoft Surface Pro 3**.
It boots straight into a full-screen, touch-first launcher for the ours-blanc web apps and does nothing else — no desktop, no updates in the background, no Bluetooth, no camera — so the CPU belongs to the audio.

| | |
|---|---|
| Base | Debian 13 "trixie", minimal (`debootstrap --variant=minbase`) |
| Kernel | `linux-image-rt-amd64` (PREEMPT_RT), threaded IRQs, USB IRQ thread at RT prio 90 (`rtirq`) |
| Audio | PipeWire + WirePlumber, 128 frames @ 48 kHz by default (2.7 ms), adjustable 32–1024 live; USB audio interfaces are always preferred |
| UI | `cage` (Wayland kiosk) + Chromium in kiosk mode, Web Audio / Web MIDI / microphone pre-allowed |
| Apps (offline) | Scores (sheet-music viewer), Tuner, Polygon Metronome, PB-100, UNIT-330, MIMICOPI — each served from `127.0.0.1` on its own port |
| Boot | Live system from a squashfs (read-only, can't break); settings and app data kept on a `obos-data` partition |

## What is tuned for performance

- **CPU:** `performance` governor, `intel_pstate` min 100 %, deep C-states off (`intel_idle.max_cstate=1`), RT throttling off.
- **Latency:** PREEMPT_RT, `threadirqs`, no watchdogs/audit, TSC clocksource, transparent hugepages off, `mitigations=off`.
- **USB:** autosuspend off everywhere, PCI runtime PM off, USB audio nodes never suspend (`period-size 64`, `headroom 0`).
- **Nothing else running:** apt timers, man-db, fstrim, time sync, extra gettys and all sleep states are masked; journal is RAM-only; Bluetooth, webcam, ME and joystick drivers are blacklisted.
- **Browser:** background throttling off, site isolation off, disk cache in RAM, `--audio-buffer-size` follows the buffer you choose.
- **Network:** Wi-Fi is powered off until you turn it on (only needed for online apps).

> `mitigations=off` disables CPU side-channel protections. That is fine for an offline instrument, and only sites on `ours-blanc.app` can be opened (all other URLs are blocked by policy).

## Get the ISO

GitHub Actions builds it on every push to `main` (download it from the run's **Artifacts**), and attaches it to a release when you push a tag like `v1.0.0`.

Build it yourself on any x86_64 Debian/Ubuntu machine (or Docker):

```bash
sudo apt install debootstrap squashfs-tools xorriso grub-pc-bin grub-efi-amd64-bin mtools python3
sudo ./build.sh                          # → out/ours-blanc-os-<date>-debian.iso
```

On an Apple-silicon Mac use Docker (`--platform linux/amd64`, slow but works):

```bash
docker run --rm --privileged --platform linux/amd64 -v "$PWD":/src -w /src debian:trixie \
  bash -c 'apt-get update && apt-get install -y debootstrap squashfs-tools xorriso grub-pc-bin grub-efi-amd64-bin mtools python3 && ./build.sh'
```

## Try it on an Apple Silicon Mac (UTM)

Every release also ships an **arm64 edition** for virtual machines on Apple Silicon:
`ours-blanc-arm64-<version>.img.xz` (disk image) and `ours-blanc-arm64-<version>.iso`.
It is the same system (kiosk, launcher, Scores, apps, updates) built for arm64, so it runs at native
speed under virtualization. Surface-specific hardware (Intel graphics, panel resolution, USB audio latency)
can only be checked on the real device.

1. Install [UTM](https://mac.getutm.app) and download `ours-blanc-arm64-<version>.img.xz`;
   double-click it in Finder to decompress it to `ours-blanc-arm64-<version>.img`.
2. UTM → **Create a New Virtual Machine → Virtualize → Linux**. Memory 4 GB, 4 CPU cores.
   Skip the ISO ("Boot from kernel image" off, no ISO), storage: any size (it is removed next).
3. Before starting it, open the VM's settings:
   - **Drives**: delete the empty drive, then **New → Import…** the `.img` file (interface: VirtIO).
   - **Display**: `virtio-gpu-gl-pci` (or `virtio-gpu-pci`).
   - **Input**: USB tablet/keyboard (default).
   - **Sound**: optional, for testing apps that play audio.
4. Start it. GRUB shows the ours-blanc OS menu, then the launcher opens full screen.
   Settings and app data persist on the image's `obos-data` partition, which grows on first boot
   (resize the image file in UTM first if you want more room).

The arm64 edition updates itself from the same releases (it only ever picks the `ours-blanc-arm64-*`
files; Surface devices only pick `ours-blanc-os-*`).

## Install on the Surface Pro 3

1. Write an image to a USB stick or microSD card with balenaEtcher (it takes both files directly):
   - **`ours-blanc-os-<version>.img.xz` — recommended**, especially for the Surface's **microSD slot**. A normal GPT disk with a FAT32 EFI partition (`EFI/BOOT/BOOTX64.EFI`) that firmware accepts from any removable media. It boots as a complete system (settings and A/B updates work), and on first boot the data partition grows to fill the card, so the card itself can be your ours-blanc OS without touching the SSD.
   - `ours-blanc-os-<version>.iso` — classic hybrid ISO for USB sticks (some firmwares, including the Surface's microSD slot, ignore it).
2. Surface UEFI: hold **Volume Up** and press **Power**. Set **Secure Boot → Disabled**, and in **Configure Alternate System Boot Order** choose **USB → SSD**.
3. Boot from the stick. It runs as-is (use *run from RAM* to unplug the stick after boot).
4. Install it on the SSD — either **next to Windows (dual boot)** or replacing Windows. See below.

## Dual boot with Windows

ours-blanc OS goes into free space on the SSD. Windows and its files stay untouched; the only change on the shared EFI partition is a new `EFI/obos` folder.

**In Windows first**

1. **Back up the BitLocker recovery key** (Settings → Privacy & security → Device encryption, or <https://account.microsoft.com/devices/recoverykey>). Changing the boot order can make Windows ask for it once.
2. **Turn off Fast Startup**: Control Panel → Power Options → *Choose what the power buttons do* → untick *Turn on fast startup*.
3. **Make room**: right-click Start → *Disk Management* → right-click **C:** → *Shrink Volume* → e.g. **20480 MB** (minimum 6 GB; 20 GB+ leaves room for lots of scores). Leave the new space *Unallocated*.

**Then from the USB stick**

4. Boot ours-blanc OS from the stick → launcher → *System* → *Install to disk…* → pick the internal SSD → **Alongside Windows** → type `INSTALL`.
5. Remove the stick and restart. A menu appears for 5 seconds:
   - **ours-blanc OS** (default)
   - **Windows**
   - Safe mode, UEFI firmware settings

The clock is kept in local time like Windows, so it is correct in both systems. To remove ours-blanc OS later, delete the `OBOS` and `obos-data` partitions in Disk Management, extend C:, and run `bcdedit /enum firmware` / remove the *obos* entry (or simply leave it; Windows Boot Manager still boots normally if chosen first in UEFI).

## Updates (no reinstall)

An installed system keeps **two copies of the OS** (`/live` and `/live-b`) next to your data partition. An update is written into the copy that is *not* running, then:

1. The next start runs the new version **once, on trial**.
2. After ~1 minute, if the kiosk and local server are healthy, the new version is **confirmed** and becomes the default.
3. If it never gets that far (crash, hang, you switch it off), the following start **automatically returns to the previous version**.

Settings, app data and downloaded scores live on `obos-data` and are never touched. The previous version stays available: boot menu → *ours-blanc OS (previous version)*, or launcher → *Software Update* → *Go back to …*.

**Installing an update** — launcher → *System* → *Software Update*:
- **Online:** turn on Wi-Fi → *Download and install*. It looks at the latest GitHub Release of this repository.
- **Offline (USB stick):** copy `ours-blanc-os-<version>.iso`, `.iso.sha256` and `.iso.sha256.sig` from a release onto a stick, plug it in → *Install from USB stick*.

Only updates **signed by this repository's CI** are accepted (ed25519; the public key is `config/update-signing.pub`, built into the image). A damaged or foreign file is rejected before anything changes. The install runs at idle priority, so you can keep playing while it downloads.

**Publishing an update:** set the new version in `VERSION` and push to the `release` branch (`git push origin main:release`) — or push a tag such as `v1.0.1`. CI builds, boot-tests, signs and publishes the release (served from GitHub's fast download CDN, unlike Actions artifacts).

One-time setup: add the private signing key as the Actions secret **`UPDATE_SIGNING_KEY`** (repo → Settings → Secrets and variables → Actions → New repository secret → paste the whole `update-signing.key` file). Without it, tagged releases fail on purpose rather than ship unsigned.

If the repository stays **private**, give the Surface a fine-grained token with read-only *Contents* access to this repo (Software Update → *Private repository access*). If you make the repository public, no token is needed.

Running from the USB stick (not installed) can't update in place — write the new ISO to the stick instead.

## Using it

- **Home:** the round button bottom-left in every app, or the Windows button/key.
- **Buffer / sample rate:** launcher → *Audio*. Changes apply to the PipeWire graph instantly; tap *Restart apps with new buffer* so the browser engine follows.
- **Audio files (MIMICOPI):** plug in a USB stick — it is mounted at `/media/usb-…` and shows up in the file picker.
- **Online apps:** launcher → *Network* → Wi-Fi on → choose a network.
- **Power button:** shuts down.

## Studio — the built-in DAW

**Studio** (first tile on the home screen) is a native DAW written in C++ with JUCE (`daw/`). It runs in the kiosk display through Xwayland and plays through PipeWire's JACK, so it shares the buffer size and audio interface chosen in Settings.

- **Multitrack recording**: audio tracks record from any input pair of the interface (arm ● then Rec); WAV files go to `~/Projects/<song>/audio/`.
- **MIDI sequencer**: instrument tracks with clips and a piano roll (tap to add, drag to move/resize, grid, duplicate). Loop by dragging on the ruler; metronome click.
- **Instruments**: OURS-BLANC 37 (the SMK-37 Pro custom-firmware synth engine, with its own panel), PB-100 (bass synth) and FM-4 (4-operator FM, 8 algorithms), plus any **VST3 / LV2** plug-in in `~/.vst3`, `~/.lv2`, `/usr/lib/vst3`, `/usr/lib/lv2` or `/opt/obos/plugins`.
- **Mixer + effects**: volume, pan, mute/solo, reverb and delay sends, an ours-blanc FX insert per track, master returns.
- **External MIDI**: every USB MIDI keyboard is opened automatically (hot-plug); it plays the selected or armed track.
- **Home** returns to the launcher. Projects are saved as `~/Projects/<song>/project.json` on the data partition.

Build it on its own: `scripts/build-studio.sh` (Debian/Ubuntu; installs the -dev packages and fetches JUCE 8.0.4). Test it without a display: `ours-blanc-studio --render demo.wav --seconds 4`.

## Scores — sheet music from Google Drive

**Windows button = switch** between the app you are playing with and your sheet music. Scores lives in its own tab, so a running metronome or synth keeps sounding while you read.

- Choose one or more Google Drive folders (e.g. *My Drive / Scores*); every PDF and image inside, including sub-folders, is downloaded to the Surface. On stage it works with Wi-Fi off.
- Tap the right / left edge, swipe, or use a USB page-turner pedal (→ / ← / Page Down / Page Up / Space).
- Two pages side by side in landscape, night mode, the PDF's own table of contents, and **bookmarks** — name a tune on a page of a big book (e.g. 黒本), then find it from the library search.
- Read-only access (`drive.readonly`); nothing is ever written to your Drive.

### One-time Google setup (about 5 minutes)

Scores signs in with your own OAuth client, so no third party is involved.

1. <https://console.cloud.google.com/> → create a project (e.g. *ours-blanc OS*).
2. **APIs & Services → Library →** enable **Google Drive API**.
3. **OAuth consent screen →** User type *External*, app name *ours-blanc OS Scores*, add your Gmail as a **test user**. (Leave it in *Testing*; no review needed for your own account.)
4. **Credentials → Create credentials → OAuth client ID →** *Web application*.
   Authorized redirect URI: `http://127.0.0.1:8090/`
5. Copy the client ID into Scores → Settings → *Advanced*, or bake it into the image by putting it in `overlay/opt/obos/apps/scores/config.json` before building.
6. Launcher → Wi-Fi on → Scores → *Connect Google Drive* → sign in → pick your folder.

Each sync briefly re-confirms your Google sign-in (usually without asking); downloaded scores stay available offline regardless.

## Updating the bundled apps

The apps in `overlay/opt/obos/apps/` are copies of `ours-blanc-sites/sites/<name>`. Refresh them with

```bash
scripts/sync-apps.sh ~/ours-blanc-sites
```

and add new ones in `overlay/opt/obos/www/apps.json` (id, port, name, tint). Fonts are downloaded at build time so the apps look the same offline.

## Repository layout

```
build.sh                    builds the ISO
config/packages.*           package lists (common / Debian release / Ubuntu smoke test)
config/chroot-setup.sh      user, services, masking, slimming
config/grub.cfg             boot menu + kernel tuning options
overlay/                    files copied into the image
  etc/…                     PipeWire, WirePlumber, limits, sysctl, modprobe, udev, polkit, Chromium policy
  usr/local/sbin/obos-tune  boot-time CPU/USB tuning
  usr/local/sbin/obos-install  install to SSD / USB
  opt/obos/bin/             kiosk session, local web server, audio settings
  opt/obos/www/             launcher (HIG-style) + CGI endpoints
  opt/obos/extension/       Home button
  opt/obos/apps/            bundled web apps
tests/smoke/                boot self-test (`SMOKE=1`), used with QEMU
```
