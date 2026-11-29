#!/bin/bash
# Boot the release ISO in QEMU (UEFI, KVM if available), wait for the self-test, screenshot the kiosk.
#   tests/boot-test.sh out/ours-blanc-os-*.iso          (x86_64, Surface edition)
#   ARCH=arm64 tests/boot-test.sh out/ours-blanc-arm64-*.iso   (Apple Silicon VM edition)
set -euo pipefail
ISO=$1; OUT=${OUT:-test-out}; mkdir -p "$OUT"
W=$(mktemp -d)
xorriso -osirrox on -indev "$ISO" -extract /live/vmlinuz "$W/vmlinuz" -extract /live/initrd.img "$W/initrd.img" >/dev/null 2>&1
ARCH=${ARCH:-amd64}
if [ "$ARCH" = arm64 ]; then
  ACCEL="-accel tcg,thread=multi -cpu max"; [ -w /dev/kvm ] && ACCEL="-accel kvm -cpu host"
  APPEND="boot=live components quiet loglevel=3 console=tty0 console=ttyAMA0,115200 obos.smoke threadirqs"
  qemu-system-aarch64 $ACCEL -m 4096 -smp 4 -machine virt \
    -kernel "$W/vmlinuz" -initrd "$W/initrd.img" -append "$APPEND" \
    -device virtio-scsi-pci -drive file="$ISO",if=none,id=cd,media=cdrom,readonly=on -device scsi-cd,drive=cd \
    -device qemu-xhci -device usb-tablet -device usb-kbd \
    -device virtio-gpu-pci -display none -serial file:"$OUT/serial.log" -monitor unix:"$W/mon",server,nowait -no-reboot &
else
  cp /usr/share/OVMF/OVMF_VARS_4M.fd "$W/vars.fd"
  ACCEL="-accel tcg -cpu max"; [ -w /dev/kvm ] && ACCEL="-accel kvm -cpu host"
  APPEND="boot=live components quiet loglevel=3 console=tty0 console=ttyS0,115200 obos.smoke threadirqs"
  qemu-system-x86_64 $ACCEL -m 4096 -smp 4 -machine q35 \
    -drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd -drive if=pflash,format=raw,file="$W/vars.fd" \
    -kernel "$W/vmlinuz" -initrd "$W/initrd.img" -append "$APPEND" \
    -drive file="$ISO",media=cdrom,readonly=on -device qemu-xhci -device usb-tablet \
    -vga virtio -display none -serial file:"$OUT/serial.log" -monitor unix:"$W/mon",server,nowait -no-reboot &
fi
QPID=$!
mon() { python3 -c "import socket,sys,time;s=socket.socket(socket.AF_UNIX);s.connect('$W/mon');time.sleep(.3);s.send((sys.argv[1]+'\n').encode());time.sleep(1.5)" "$1"; }
for i in $(seq 1 ${WAIT_STEPS:-180}); do
  grep -qa 'SMOKE READY' "$OUT/serial.log" 2>/dev/null && break
  kill -0 $QPID 2>/dev/null || break; sleep 5
done
sleep 8; mon "screendump $W/kiosk.ppm" || true
python3 -c "from PIL import Image; Image.open('$W/kiosk.ppm').save('$OUT/kiosk.png')" 2>/dev/null || cp "$W/kiosk.ppm" "$OUT/" 2>/dev/null || true
for i in $(seq 1 30); do kill -0 $QPID 2>/dev/null || break; sleep 2; done; kill $QPID 2>/dev/null || true
grep -a 'SMOKE' "$OUT/serial.log" | sed 's/^\[ *[0-9.]*\] //' | tee "$OUT/results.txt"
grep -q 'SMOKE SMOKE-DONE' "$OUT/results.txt" || { echo "self-test did not finish"; exit 1; }
for u in obos-kiosk obos-tune; do grep -q "unit:$u *active" "$OUT/results.txt" || { echo "$u not active"; exit 1; }; done
grep -q 'user:obos-httpd *active' "$OUT/results.txt" || { echo "web server not active"; exit 1; }
grep -qE 'SMOKE chromium +[1-9]' "$OUT/results.txt" || { echo "Chromium is not running"; exit 1; }
grep -q '"realtime":true' "$OUT/results.txt" || { echo "kernel is not PREEMPT_RT"; exit 1; }
echo "BOOT TEST PASSED"
