#!/usr/bin/env bash
# Build ours-blanc Studio (daw/) for the machine this runs on and print the binary's path.
#   scripts/build-studio.sh [build-dir]
# Needs a Debian/Ubuntu host of the same release and architecture as the image (CI: debian:trixie).
set -euo pipefail
HERE=$(cd "$(dirname "$0")/.." && pwd)
B=${1:-$HERE/work/studio-build}
DEPS="cmake ninja-build g++ git pkg-config libasound2-dev libjack-jackd2-dev libfreetype-dev libfontconfig1-dev
      libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev libxrender-dev"
missing=""
for p in $DEPS; do dpkg -s "$p" >/dev/null 2>&1 || missing="$missing $p"; done
if [ -n "$missing" ]; then
  echo "build-studio: installing$missing" >&2
  DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends $missing >&2
fi
EXTRA=()
[ -n "${JUCE_DIR:-}" ] && EXTRA+=("-DJUCE_DIR=$JUCE_DIR")
cmake -S "$HERE/daw" -B "$B" -G Ninja -DCMAKE_BUILD_TYPE=Release "${EXTRA[@]}" >&2
cmake --build "$B" -j"${JOBS:-$(nproc)}" >&2
BIN="$B/OursBlancStudio_artefacts/Release/ours-blanc-studio"
strip "$BIN"
echo "$BIN"
