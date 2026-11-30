# Shared helpers for the launcher's CGI endpoints (busybox httpd, runs as "musician").
CONF_DIR=$HOME/.config/obos
CONF=$CONF_DIR/audio.conf
mkdir -p "$CONF_DIR"
[ -f "$CONF" ] && . "$CONF"

param() {  # param NAME [string]  -> url-decoded value from QUERY_STRING (or given string)
  printf '%s' "${2:-$QUERY_STRING}" | tr '&' '\n' | sed -n "s/^$1=//p" | head -n1 | tr '+' ' ' | { read -r v || true; busybox httpd -d "$v"; }
}
jstr() { printf '"%s"' "$(printf '%s' "$1" | sed 's/\\/\\\\/g; s/"/\\"/g' | tr -d '\000-\037')"; }
json_headers() { printf 'Content-Type: application/json\r\nCache-Control: no-store\r\n\r\n'; }
save_conf() {
  printf 'BUFFER=%s\nRATE=%s\nWIFI=%s\nSLEEP=%s\nROTLOCK=%s\n' "${BUFFER:-128}" "${RATE:-48000}" "${WIFI:-off}" "${SLEEP:-10}" "${ROTLOCK:-0}" > "$CONF.tmp" && mv "$CONF.tmp" "$CONF"
}

. /opt/obos/lib/net.sh
shellcmd() { [ -p /run/obos/cmd ] && timeout 2 sh -c 'printf "%s\n" "$1" > /run/obos/cmd' _ "$1"; }
