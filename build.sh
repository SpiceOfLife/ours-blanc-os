#!/usr/bin/env bash
# Build the ours-blanc OS live ISO for Microsoft Surface Pro 3.
#
#   sudo ./build.sh                 # release build (Debian 13 "trixie", PREEMPT_RT kernel)
#   sudo DISTRO=ubuntu ./build.sh   # smoke-test build (Ubuntu 24.04, no browser) for CI/sandbox checks
#   sudo SMOKE=1 ./build.sh         # adds a boot self-test that prints results to the serial port
#   ARCH=arm64 (on an arm64 host)   # Apple Silicon virtual-machine edition (UTM / QEMU)
#
# Host requirements: x86_64 Linux, root, debootstrap squashfs-tools xorriso
# grub-pc-bin grub-efi-amd64-bin mtools python3 dosfstools gdisk e2fsprogs xz-utils.
set -euo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
DISTRO=${DISTRO:-debian}
VERSION=${VERSION:-$(date +%Y.%m.%d)}
WORK=${WORK:-$HERE/work}
OUT=${OUT:-$HERE/out}
SMOKE=${SMOKE:-0}
ARCH=${ARCH:-$(dpkg --print-architecture)}
case $ARCH in
  amd64) NAME=ours-blanc-os ;;      # Surface Pro 3
  arm64) NAME=ours-blanc-arm64 ;;   # Apple Silicon VM. Different prefix: x86 devices must never pick it as an update.
  *) echo "Unsupported ARCH=$ARCH" >&2; exit 1 ;;
esac
[ "$ARCH" = "$(dpkg --print-architecture)" ] || { echo "Build $ARCH on an $ARCH host." >&2; exit 1; }
ROOT=$WORK/rootfs
ISO=$WORK/iso

case $DISTRO in
  debian)
    SUITE=trixie
    MIRROR=${MIRROR:-http://deb.debian.org/debian}
    COMPONENTS=main,contrib,non-free-firmware
    ;;
  ubuntu)
    SUITE=noble
    MIRROR=${MIRROR:-http://archive.ubuntu.com/ubuntu}
    COMPONENTS=main,universe,restricted,multiverse
    ;;
  *) echo "Unknown DISTRO=$DISTRO" >&2; exit 1 ;;
esac

log() { printf '\033[1;36m==> %s\033[0m\n' "$*"; }

cleanup() {
  for m in dev/pts dev proc sys run; do
    mountpoint -q "$ROOT/$m" 2>/dev/null && umount -l "$ROOT/$m" || true
  done
}
trap cleanup EXIT

[ "$(id -u)" = 0 ] || { echo "Run as root." >&2; exit 1; }

log "Preparing work dirs ($DISTRO $SUITE, version $VERSION)"
cleanup
rm -rf "$WORK"
mkdir -p "$ROOT" "$ISO/live" "$ISO/boot/grub" "$OUT"

# Keep docs, man pages and non-English locales out of the image.
mkdir -p "$ROOT/etc/dpkg/dpkg.cfg.d"
cat > "$ROOT/etc/dpkg/dpkg.cfg.d/01-obos-nodoc" <<'EOF'
path-exclude /usr/share/doc/*
path-include /usr/share/doc/*/copyright
path-exclude /usr/share/man/*
path-exclude /usr/share/info/*
path-exclude /usr/share/lintian/*
path-exclude /usr/share/locale/*
path-include /usr/share/locale/en*
path-include /usr/share/locale/ja*
path-include /usr/share/locale/locale.alias
EOF

log "Bootstrapping base system"
debootstrap --variant=minbase --components="$COMPONENTS" \
  --include=ca-certificates,gnupg "$SUITE" "$ROOT" "$MIRROR"

log "Configuring apt sources"
if [ "$DISTRO" = debian ]; then
  cat > "$ROOT/etc/apt/sources.list" <<EOF
deb $MIRROR $SUITE ${COMPONENTS//,/ }
deb $MIRROR $SUITE-updates ${COMPONENTS//,/ }
deb http://security.debian.org/debian-security $SUITE-security ${COMPONENTS//,/ }
EOF
else
  cat > "$ROOT/etc/apt/sources.list" <<EOF
deb $MIRROR $SUITE ${COMPONENTS//,/ }
deb $MIRROR $SUITE-updates ${COMPONENTS//,/ }
deb http://security.ubuntu.com/ubuntu $SUITE-security ${COMPONENTS//,/ }
EOF
fi
cat > "$ROOT/etc/apt/apt.conf.d/90-obos" <<'EOF'
APT::Install-Recommends "false";
APT::Install-Suggests "false";
EOF
# Don't start services inside the chroot.
printf '#!/bin/sh\nexit 101\n' > "$ROOT/usr/sbin/policy-rc.d"
chmod +x "$ROOT/usr/sbin/policy-rc.d"

mount --bind /dev "$ROOT/dev"
mount --bind /dev/pts "$ROOT/dev/pts"
mount -t proc proc "$ROOT/proc"
mount -t sysfs sys "$ROOT/sys"
mount -t tmpfs tmpfs "$ROOT/run"

PKGS=""
for f in common "$DISTRO" "arch-$ARCH" "$DISTRO-$ARCH"; do
  [ -f "$HERE/config/packages.$f" ] && PKGS="$PKGS $(grep -vE '^\s*(#|$)' "$HERE/config/packages.$f" | tr '\n' ' ' || true)"
done
log "Installing packages"
chroot "$ROOT" /usr/bin/env DEBIAN_FRONTEND=noninteractive bash -c \
  "apt-get update && apt-get -y install $PKGS"

log "Copying overlay"
cp -a "$HERE/overlay/." "$ROOT/"
echo "$VERSION" > "$ROOT/etc/obos-release"
echo "$NAME" > "$ROOT/etc/obos-name"
# Intel graphics early KMS only exists on x86.
[ "$ARCH" = amd64 ] || rm -f "$ROOT/etc/initramfs-tools/modules"
install -m 644 "$HERE/config/update-signing.pub" "$ROOT/opt/obos/update-signing.pub"

if [ "${STUDIO:-1}" != 0 ]; then
  log "Building ours-blanc Studio (native DAW)"
  STUDIO_BIN=${STUDIO_BIN:-$("$HERE/scripts/build-studio.sh" "$WORK/studio-build")}
  install -D -m 755 "$STUDIO_BIN" "$ROOT/opt/obos/studio/ours-blanc-studio"
fi

log "Building the shell daemon (obos-inputd)"
command -v gcc >/dev/null || DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends gcc libc6-dev >/dev/null
gcc -O2 -Wall -Wno-misleading-indentation -Wno-format-truncation -o "$ROOT/usr/local/sbin/obos-inputd" "$HERE/daemon/obos-inputd.c"

log "Bundling web apps"
python3 "$HERE/scripts/gen-apps-list.py" "$ROOT/opt/obos/www/apps.json" > "$ROOT/opt/obos/apps.list"
if [ "${VENDOR_FONTS:-auto}" != no ]; then
  python3 "$HERE/scripts/vendor-fonts.py" "$ROOT/opt/obos/apps" 2>/dev/null \
    || echo "   (Google Fonts not reachable: apps fall back to system fonts)"
fi

log "Running chroot setup"
cp "$HERE/config/chroot-setup.sh" "$ROOT/tmp/chroot-setup.sh"
chroot "$ROOT" /usr/bin/env DISTRO="$DISTRO" SMOKE="$SMOKE" bash /tmp/chroot-setup.sh
rm -f "$ROOT/tmp/chroot-setup.sh" "$ROOT/usr/sbin/policy-rc.d"

cleanup

log "Collecting kernel and initrd"
KVER=$(ls "$ROOT/lib/modules" | sort -V | tail -1)
cp "$ROOT/boot/vmlinuz-$KVER" "$ISO/live/vmlinuz"
cp "$ROOT/boot/initrd.img-$KVER" "$ISO/live/initrd.img"
echo "$VERSION" > "$ISO/live/obos.id"
echo "ours-blanc OS" > "$ISO/obos.medium"

log "Creating squashfs"
mksquashfs "$ROOT" "$ISO/live/filesystem.squashfs" -noappend -comp zstd -Xcompression-level 19 \
  -b 1M -e boot -wildcards -e 'var/cache/apt/archives/*.deb' -e 'var/lib/apt/lists/*'

log "Writing GRUB config"
EXTRA=""
[ "$SMOKE" = 1 ] && EXTRA="console=ttyS0,115200 console=tty0 obos.smoke=install"
sed -e "s|@VERSION@|$VERSION|g" -e "s|@EXTRA@|$EXTRA|g" "$HERE/config/grub.cfg" > "$ISO/boot/grub/grub.cfg"

log "Building hybrid UEFI/BIOS ISO"
ISO_FILE="$OUT/$NAME-$VERSION.iso"
grub-mkrescue -o "$ISO_FILE" "$ISO" -- -volid OBOS >/dev/null 2>&1
( cd "$OUT" && sha256sum "$(basename "$ISO_FILE")" > "$(basename "$ISO_FILE").sha256" )

log "Building flashable disk image (microSD / USB)"
IMG_FILE="$OUT/$NAME-$VERSION.img"
ARCH=$ARCH "$HERE/scripts/make-img.sh" "$ISO" "$IMG_FILE"
xz -T0 -6 -f "$IMG_FILE"
( cd "$OUT" && sha256sum "$(basename "$IMG_FILE").xz" > "$(basename "$IMG_FILE").xz.sha256" )
log "Done: $ISO_FILE ($(du -h "$ISO_FILE" | cut -f1)), $IMG_FILE.xz ($(du -h "$IMG_FILE.xz" | cut -f1))"
