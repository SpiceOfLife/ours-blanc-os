#!/bin/sh
# Refresh the bundled apps from a local ours-blanc-sites checkout.
#   scripts/sync-apps.sh ~/ours-blanc-sites
set -eu
SRC=${1:?path to ours-blanc-sites}
DST=$(cd "$(dirname "$0")/.." && pwd)/overlay/opt/obos/apps
for id in $(python3 -c 'import json,sys; [print(a["id"]) for a in json.load(open(sys.argv[1]))["apps"]]' "$DST/../www/apps.json"); do
  [ -d "$SRC/sites/$id" ] || { echo "skip $id (not in $SRC/sites)"; continue; }
  rm -rf "${DST:?}/$id"; mkdir -p "$DST/$id"
  (cd "$SRC/sites/$id" && find . -type f \
     ! -name '_worker.js' ! -name '_headers' ! -name '*.txt' ! -name 'robots.txt' ! -name 'sitemap.xml' ! -name 'og.png' \
     ! -path './pro/*' ! -path './privacy/*' ! -path './r36s/*' -exec cp --parents {} "$DST/$id/" \;)
  echo "synced $id"
done
