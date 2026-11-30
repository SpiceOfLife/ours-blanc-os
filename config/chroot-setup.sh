#!/bin/bash
# Runs inside the image chroot. Turns a minimal Debian into the music appliance.
set -euo pipefail

echo obos > /etc/hostname
printf '127.0.0.1 localhost\n127.0.1.1 obos\n' > /etc/hosts
ln -sf /usr/share/zoneinfo/Asia/Tokyo /etc/localtime
echo Asia/Tokyo > /etc/timezone
echo 'LANG=C.UTF-8' > /etc/default/locale
# Windows keeps the hardware clock in local time; do the same so the clock is right after switching OS.
printf '0.0 0 0.0\n0\nLOCAL\n' > /etc/adjtime

# --- the one and only user ---
id musician >/dev/null 2>&1 || useradd -m -u 1000 -s /bin/bash musician
usermod -aG systemd-journal musician 2>/dev/null || true   # (Diagnostics shows the Wi-Fi log)
for g in audio video input render netdev plugdev; do
  getent group "$g" >/dev/null || groupadd -r "$g"
  usermod -aG "$g" musician
done
passwd -l musician >/dev/null
passwd -l root >/dev/null

# Persistence mounts need their lower dirs to exist in the image.
install -d -m 700 /var/lib/iwd

# --- permissions on our scripts ---
chmod 0755 /opt/obos/bin/* /opt/obos/www/cgi-bin/* /usr/local/sbin/* 2>/dev/null || true

# --- services ---
systemctl enable obos-kiosk.service obos-tune.service obos-update-confirm.service obos-growdata.service
systemctl enable obos-smoke.service   # inert unless booted with obos.smoke
[ "${SMOKE:-0}" = 1 ] && systemctl mask serial-getty@ttyS0.service
systemctl enable iwd.service systemd-resolved.service systemd-timesyncd.service 2>/dev/null || true
systemctl enable obos-wifi-restore.service obos-wifi-save.path obos-netwatch.service obos-inputd.service
# Name resolution goes through systemd-resolved (iwd hands it the DNS servers from DHCP).
# debootstrap leaves the build machine's resolv.conf here otherwise.
ln -sfn ../run/systemd/resolve/stub-resolv.conf /etc/resolv.conf
systemctl enable rtirq.service 2>/dev/null || true
systemctl set-default graphical.target
systemctl --global enable obos-httpd.service
systemctl --global enable pipewire.socket pipewire-pulse.socket wireplumber.service 2>/dev/null || true
# JACK applications (Studio, plug-in hosts) get PipeWire's libjack: same graph, same buffer as everything else.
JACKLIB=$(dirname "$(find /usr/lib -path '*pipewire-0.3/jack/libjack.so.0' 2>/dev/null | head -1)" 2>/dev/null)
if [ -n "$JACKLIB" ] && [ "$JACKLIB" != . ]; then echo "$JACKLIB" > /etc/ld.so.conf.d/pipewire-jack.conf; ldconfig; fi
# Plug-ins: system-wide folders that Studio scans (users can add more in ~/.vst3 and ~/.lv2).
mkdir -p /opt/obos/plugins /usr/lib/vst3 /usr/lib/lv2

# Nothing in the background that could steal CPU time during a performance.
for u in apt-daily.timer apt-daily-upgrade.timer man-db.timer e2scrub_all.timer e2scrub_reap.service \
         fstrim.timer dpkg-db-backup.timer \
         sleep.target suspend.target hibernate.target hybrid-sleep.target suspend-then-hibernate.target \
         getty@tty2.service getty@tty3.service getty@tty4.service getty@tty5.service getty@tty6.service; do
  systemctl mask "$u" >/dev/null 2>&1 || true
done

# live-boot: run the live system as the musician (no live-config needed).
# Boot animation (Plymouth "ours-blanc" theme; the kiosk takes over from its last frame)
if command -v plymouth-set-default-theme >/dev/null; then
  plymouth-set-default-theme ours-blanc || true
  printf '[Daemon]\nTheme=ours-blanc\nShowDelay=0\nDeviceTimeout=8\n' > /etc/plymouth/plymouthd.conf
fi
update-initramfs -u -k all

# --- slim down ---
apt-get -y --purge autoremove
apt-get clean
rm -rf /var/lib/apt/lists/* /var/cache/apt/*.bin /var/log/*.log /tmp/* 2>/dev/null || true
: > /etc/machine-id
rm -f /var/lib/dbus/machine-id

