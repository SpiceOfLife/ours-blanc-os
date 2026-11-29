#!/bin/bash
# Build a ready-to-flash disk image (for microSD cards / USB sticks) from the ISO tree.
#
#   scripts/make-img.sh <iso-tree-dir> <out.img>
#
# Layout (same as an "Erase disk" install, which firmware treats like any normal disk):
#   GPT
#   1: OBOS-EFI  FAT32, EFI system partition: EFI/BOOT/BOOTX64.EFI (GRUB), /boot/grub, /live, /obos.medium
#   2: obos-data ext4, settings + app data (grows to fill the card on first boot)
# Needs no loop devices or root: mtools, mkfs.vfat, mke2fs, sgdisk, grub-mkimage.
set -euo pipefail
SRC=$1; OUT=$2
ESP_MIB=${ESP_MIB:-2560}       # room for two OS copies (A/B updates)
DATA_MIB=${DATA_MIB:-256}      # grows on first boot
ARCH=${ARCH:-amd64}
case $ARCH in
  amd64) GT=x86_64-efi; BOOTEFI=BOOTX64.EFI; VIDEO="efi_gop efi_uga" ;;
  arm64) GT=arm64-efi;  BOOTEFI=BOOTAA64.EFI; VIDEO="efi_gop" ;;
esac
GRUBLIB=${GRUBLIB:-/usr/lib/grub/$GT}
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
export MTOOLS_SKIP_CHECK=1

# --- GRUB for removable media: loads /boot/grub/grub.cfg from the partition it was started from
grub-mkimage -O $GT -o "$W/$BOOTEFI" -p /boot/grub \
  part_gpt part_msdos fat ext2 normal configfile search search_fs_file search_label \
  echo test loadenv all_video $VIDEO gfxterm font linux chain efifwsetup

# --- FAT32 system partition
truncate -s "${ESP_MIB}M" "$W/esp.img"
mkfs.vfat -F 32 -n OBOS-EFI "$W/esp.img" >/dev/null
M="-i $W/esp.img"
mmd $M ::/EFI ::/EFI/BOOT ::/boot ::/boot/grub ::/boot/grub/$GT ::/boot/grub/fonts ::/live
mcopy $M "$W/$BOOTEFI" ::/EFI/BOOT/$BOOTEFI
mcopy $M "$SRC"/live/{vmlinuz,initrd.img,filesystem.squashfs,obos.id} ::/live/
mcopy $M "$SRC/boot/grub/grub.cfg" ::/boot/grub/grub.cfg
mcopy $M "$GRUBLIB"/*.mod "$GRUBLIB"/*.lst ::/boot/grub/$GT/
FONT=$(ls "$SRC"/boot/grub/fonts/unicode.pf2 /usr/share/grub/unicode.pf2 2>/dev/null | head -1 || true)
[ -n "$FONT" ] && mcopy $M "$FONT" ::/boot/grub/fonts/unicode.pf2
echo "ours-blanc OS" > "$W/obos.medium"; mcopy $M "$W/obos.medium" ::/obos.medium
grub-editenv "$W/grubenv" create; grub-editenv "$W/grubenv" set obos_slot=live
mcopy $M "$W/grubenv" ::/boot/grub/grubenv

# --- ext4 settings partition (live-boot persistence)
mkdir -p "$W/data"; printf '/home union\n/var/lib/iwd union\n' > "$W/data/persistence.conf"
truncate -s "${DATA_MIB}M" "$W/data.img"
mke2fs -q -t ext4 -L obos-data -d "$W/data" "$W/data.img"

# --- assemble GPT disk
TOTAL=$((1 + ESP_MIB + DATA_MIB + 1))
rm -f "$OUT"; truncate -s "${TOTAL}M" "$OUT"
sgdisk -o \
  -n 1:1MiB:+${ESP_MIB}MiB -t 1:ef00 -c 1:OBOS-EFI \
  -n 2:0:+${DATA_MIB}MiB   -t 2:8300 -c 2:obos-data "$OUT" >/dev/null
dd if="$W/esp.img"  of="$OUT" bs=1M seek=1 conv=notrunc,sparse status=none
dd if="$W/data.img" of="$OUT" bs=1M seek=$((1 + ESP_MIB)) conv=notrunc,sparse status=none
sgdisk -v "$OUT" | tail -1
echo "disk image: $OUT (${TOTAL} MiB)"
