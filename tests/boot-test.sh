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
    -device virtio-gpu-pci,xres=${XRES:-2160},yres=${YRES:-1440} -display none -serial file:"$OUT/serial.log" -monitor unix:"$W/mon",server,nowait -no-reboot &
else
  cp /usr/share/OVMF/OVMF_VARS_4M.fd "$W/vars.fd"
  ACCEL="-accel tcg -cpu max"; [ -w /dev/kvm ] && ACCEL="-accel kvm -cpu host"
  APPEND="boot=live components quiet loglevel=3 console=tty0 console=ttyS0,115200 obos.smoke threadirqs"
  qemu-system-x86_64 $ACCEL -m 4096 -smp 4 -machine q35 \
    -drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd -drive if=pflash,format=raw,file="$W/vars.fd" \
    -kernel "$W/vmlinuz" -initrd "$W/initrd.img" -append "$APPEND" \
    -drive file="$ISO",media=cdrom,readonly=on -device qemu-xhci -device usb-tablet \
    -audiodev none,id=snd0 -device intel-hda -device hda-duplex,audiodev=snd0 \
    -vga none -device virtio-vga,xres=${XRES:-2160},yres=${YRES:-1440} -display none -serial file:"$OUT/serial.log" -monitor unix:"$W/mon",server,nowait -no-reboot &
fi
QPID=$!
mon() { python3 -c "import socket,sys,time;s=socket.socket(socket.AF_UNIX);s.connect('$W/mon');time.sleep(.3);s.send((sys.argv[1]+'\n').encode());time.sleep(1.5)" "$1"; }
for i in $(seq 1 ${WAIT_STEPS:-180}); do
  if [ -z "${KEYS_SENT:-}" ] && grep -qa 'SMOKE KEYWAIT' "$OUT/serial.log" 2>/dev/null; then
    KEYS_SENT=1; for k in k e y s; do mon "sendkey $k" || true; done
  fi
  grep -qa 'SMOKE READY' "$OUT/serial.log" 2>/dev/null && break
  kill -0 $QPID 2>/dev/null || break; sleep 5
done
sleep 8; mon "screendump $W/kiosk.ppm" || true
python3 -c "from PIL import Image; Image.open('$W/kiosk.ppm').save('$OUT/kiosk.png')" 2>/dev/null || cp "$W/kiosk.ppm" "$OUT/" 2>/dev/null || true
# Then the self-test opens Studio from the launcher.
for i in $(seq 1 ${STUDIO_STEPS:-40}); do
  grep -qa 'SMOKE STUDIO-SHOT' "$OUT/serial.log" 2>/dev/null && break
  kill -0 $QPID 2>/dev/null || break; sleep 3
done
sleep 3; mon "screendump $W/studio.ppm" || true
python3 -c "from PIL import Image; Image.open('$W/studio.ppm').save('$OUT/studio.png')" 2>/dev/null || true
for i in $(seq 1 30); do kill -0 $QPID 2>/dev/null || break; sleep 2; done; kill $QPID 2>/dev/null || true
grep -a 'SMOKE' "$OUT/serial.log" | sed 's/^\[ *[0-9.]*\] //' | tee "$OUT/results.txt"
# The kiosk must fill the whole screen (catches scaling bugs that draw the page into one corner).
python3 - "$W/kiosk.ppm" <<'PY' | tee -a "$OUT/results.txt"
import sys
from PIL import Image
im = Image.open(sys.argv[1]).convert("RGB"); w, h = im.size
small = im.resize((w // 4, h // 4)); px = small.load(); sw, sh = small.size
bg = max(small.getcolors(sw * sh), key=lambda c: c[0])[1]
xs = [x for x in range(sw) for y in range(0, sh, 2) if sum(abs(a - b) for a, b in zip(px[x, y], bg)) > 40]
ys = [y for y in range(sh) for x in range(0, sw, 2) if sum(abs(a - b) for a, b in zip(px[x, y], bg)) > 40]
right = (max(xs) + 1) / sw if xs else 0; bottom = (max(ys) + 1) / sh if ys else 0
print(f"SCREEN {w}x{h} content-right={right:.2f} content-bottom={bottom:.2f}")
print("SCREEN FILLED" if right > 0.8 and bottom > 0.8 else "SCREEN NOT-FILLED")
PY
# Studio must be on screen and different from the launcher.
python3 - "$W/kiosk.ppm" "$W/studio.ppm" <<'PY' | tee -a "$OUT/results.txt" || true
import sys
from PIL import Image, ImageChops
a = Image.open(sys.argv[1]).convert("RGB").resize((270, 180)); b = Image.open(sys.argv[2]).convert("RGB").resize((270, 180))
diff = sum(1 for p in ImageChops.difference(a, b).getdata() if sum(p) > 60) / (270 * 180)
colors = len(b.getcolors(270 * 180) or [])
print(f"STUDIO-SCREEN changed={diff:.2f} colors={colors}")
print("STUDIO-SCREEN SHOWN" if diff > 0.3 and colors > 20 else "STUDIO-SCREEN MISSING")
PY
grep -q 'SCREEN FILLED' "$OUT/results.txt" || { echo "the kiosk does not fill the screen"; exit 1; }
grep -qE 'SMOKE resolv.conf +\.\./run/systemd/resolve/stub-resolv.conf resolved=active' "$OUT/results.txt" || { echo "DNS is not set up through systemd-resolved"; exit 1; }
grep -qE 'SMOKE wifi-persist +restore=success path=active' "$OUT/results.txt" || { echo "Wi-Fi persistence units not running"; exit 1; }
grep -qE 'SMOKE lastkey +Key[A-Z]' "$OUT/results.txt" || { echo "keyboard input does not reach the launcher"; exit 1; }
grep -qE 'SMOKE studio-render +RENDER .*peak=0\.0*[1-9]' "$OUT/results.txt" || { echo "Studio does not render audio"; exit 1; }
grep -qE 'SMOKE studio-selftest +SELFTEST ok' "$OUT/results.txt" || { echo "Studio recording/save self-test failed"; exit 1; }
grep -qE 'SMOKE studio +unit=active xwayland=[0-9]' "$OUT/results.txt" || { echo "Studio did not start from the launcher"; exit 1; }
grep -q 'STUDIO-SCREEN SHOWN' "$OUT/results.txt" || { echo "Studio is not on screen"; exit 1; }
grep -qE 'SMOKE netstate +online' "$OUT/results.txt" || { echo "no network over the (virtual) Ethernet cable: DHCP via obos-netwatch failed"; exit 1; }
grep -qE 'SMOKE files +\{"ok":true,"drives":' "$OUT/results.txt" || { echo "USB/SD drive listing failed"; exit 1; }
grep -qE 'SMOKE inputd +active .*"cpu":[0-9]+' "$OUT/results.txt" || { echo "shell daemon not running"; exit 1; }
grep -qE 'SMOKE shell-volume +"volume":40' "$OUT/results.txt" || { echo "volume control does not work"; exit 1; }
grep -qE 'SMOKE shell-lock +sleep: "asleep":true,"locked":true \| unlock: "asleep":false,"locked":false' "$OUT/results.txt" || { echo "sleep/lock does not work"; exit 1; }
grep -q 'SMOKE SMOKE-DONE' "$OUT/results.txt" || { echo "self-test did not finish"; exit 1; }
for u in obos-kiosk obos-tune; do grep -q "unit:$u *active" "$OUT/results.txt" || { echo "$u not active"; exit 1; }; done
grep -q 'user:obos-httpd *active' "$OUT/results.txt" || { echo "web server not active"; exit 1; }
grep -qE 'SMOKE chromium +[1-9]' "$OUT/results.txt" || { echo "Chromium is not running"; exit 1; }
grep -q '"realtime":true' "$OUT/results.txt" || { echo "kernel is not PREEMPT_RT"; exit 1; }
echo "BOOT TEST PASSED"
