#!/usr/bin/env python3
"""apps.json -> 'id port' lines for obos-httpd."""
import json, sys
for a in json.load(open(sys.argv[1]))["apps"]:
    print(a["id"], int(a["port"]))
