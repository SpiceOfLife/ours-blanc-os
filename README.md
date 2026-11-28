# ours-blanc OS

A single-purpose music operating system for the **Microsoft Surface Pro 3**.
It boots straight into a full-screen, touch-first launcher for the ours-blanc web apps and does nothing else — no desktop, no updates in the background, no Bluetooth, no camera — so the CPU belongs to the audio.

| | |
|---|---|
| Base | Debian 13 "trixie", minimal (`debootstrap --variant=minbase`) |
| Kernel | `linux-image-rt-amd64` (PREEMPT_RT), threaded IRQs, USB IRQ thread at RT prio 90 (`rtirq`) |
| Audio | PipeWire + WirePlumber, 128 frames @ 48 kHz by default (2.7 ms), adjustable 32–1024 live; USB audio interfaces are always preferred |
| UI | `cage` (Wayland kiosk) + Chromium in kiosk mode, Web Audio / Web MIDI / microphone pre-allowed |
| Apps (offline) | Tuner, Polygon Metronome, PB-100, UNIT-330, MIMICOPI — each served from `127.0.0.1` on its own port |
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

## Install on the Surface Pro 3

1. Write the ISO to a USB stick (balenaEtcher, or `dd if=… of=/dev/diskN bs=4m`).
2. Surface UEFI: hold **Volume Up** and press **Power**. Set **Secure Boot → Disabled**, and in **Configure Alternate System Boot Order** choose **USB → SSD**.
3. Boot from the stick. It runs as-is (use *run from RAM* to unplug the stick after boot).
4. To install to the internal SSD (**this erases Windows**): launcher → *System* → *Install to disk…*, pick the internal disk, type `ERASE`. Afterwards remove the stick and restart.
   You can also install onto a second USB stick the same way to get a stick that keeps your settings.

## Using it

- **Home:** the round button bottom-left in every app, or the Windows button/key.
- **Buffer / sample rate:** launcher → *Audio*. Changes apply to the PipeWire graph instantly; tap *Restart apps with new buffer* so the browser engine follows.
- **Audio files (MIMICOPI):** plug in a USB stick — it is mounted at `/media/usb-…` and shows up in the file picker.
- **Online apps:** launcher → *Network* → Wi-Fi on → choose a network.
- **Power button:** shuts down.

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
