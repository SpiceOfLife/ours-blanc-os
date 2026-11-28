#!/usr/bin/env python3
"""Download the Google Fonts each bundled app uses so the apps look right offline.

Rewrites <link href="https://fonts.googleapis.com/css2?..."> in apps/<id>/index.html
to a local fonts/fonts.css. Exits non-zero if Google Fonts can't be reached.
"""
import pathlib, re, sys, urllib.request, hashlib

UA = "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/130.0 Safari/537.36"
def get(url):
    return urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": UA}), timeout=20).read()

root = pathlib.Path(sys.argv[1])
for html in sorted(root.glob("*/index.html")):
    src = html.read_text(encoding="utf-8")
    links = re.findall(r'href="(https://fonts\.googleapis\.com/css2\?[^"]+)"', src)
    if not links:
        continue
    fontdir = html.parent / "fonts"
    css_all = []
    for link in links:
        css = get(link.replace("&amp;", "&")).decode()
        for url in set(re.findall(r"url\((https://fonts\.gstatic\.com/[^)]+)\)", css)):
            fontdir.mkdir(exist_ok=True)
            name = hashlib.sha1(url.encode()).hexdigest()[:16] + ".woff2"
            (fontdir / name).write_bytes(get(url))
            css = css.replace(url, name)
        css_all.append(css)
        src = src.replace(f'href="{link}"', 'href="fonts/fonts.css"')
    fontdir.mkdir(exist_ok=True)
    (fontdir / "fonts.css").write_text("\n".join(css_all))
    src = re.sub(r'<link[^>]+(fonts\.gstatic\.com|preconnect[^>]+fonts\.googleapis\.com)[^>]*>', "", src)
    html.write_text(src, encoding="utf-8")
    print(f"   fonts vendored for {html.parent.name}")
