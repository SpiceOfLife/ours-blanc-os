# Wi-Fi / network helpers (sourced by the launcher's CGI scripts and obos-update)
wifi_dev() { iwctl device list 2>/dev/null | sed 's/\x1b\[[0-9;]*m//g' | awk '$1 ~ /^(wl|mlan)/ {print $1; exit}'; }
# Network state in one word: off | disconnected | connecting | noip | noroute | online
#   (Wi-Fi "connected" in iwd does not mean the Surface has an IP address yet.)
net_state() {
  local dev st
  # any interface with an address and a default route (Wi-Fi, USB Ethernet, phone tethering) = online
  if ip -4 route show default 2>/dev/null | grep -q . && ip -4 -o addr show scope global 2>/dev/null | grep -q ' inet '; then echo online; return; fi
  dev=$(wifi_dev)
  [ -n "$dev" ] || { ip -4 route show default 2>/dev/null | grep -q . && echo online || echo off; return; }
  iwctl device "$dev" show 2>/dev/null | sed 's/\x1b\[[0-9;]*m//g' | grep -q 'Powered *on' || { echo off; return; }
  st=$(iwctl station "$dev" show 2>/dev/null | sed 's/\x1b\[[0-9;]*m//g' | sed -n 's/^ *State *//p' | awk '{print $1}')
  case $st in connected|connecting|roaming) ;; *) echo disconnected; return ;; esac
  ip -4 -o addr show dev "$dev" 2>/dev/null | grep -q ' inet ' || { [ "$st" = connecting ] && echo connecting || echo noip; return; }
  ip -4 route show default 2>/dev/null | grep -q . || { echo noroute; return; }
  echo online
}
net_message() {
  case $1 in
    off) echo "Wi-Fi is off" ;;
    disconnected) echo "Wi-Fi is not connected to a network" ;;
    connecting|noip) echo "Connected to Wi-Fi, but no IP address yet (DHCP)" ;;
    noroute) echo "Connected to Wi-Fi, but no route to the internet" ;;
    *) echo "" ;;
  esac
}
