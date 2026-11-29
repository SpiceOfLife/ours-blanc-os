#!/usr/bin/env python3
"""apps.json -> 'id port' lines for obos-httpd."""
import json, sys
for a in json.load(open(sys.argv[1]))["apps"]:
    if a.get("native"): continue   # native apps (Studio) are not served over HTTP
    print(a["id"], int(a["port"]))
