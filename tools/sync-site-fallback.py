#!/usr/bin/env python3
"""Copy data/trainers.json into the offline fallback inside assets/js/app.js.

The site loads data/trainers.json with fetch(). When index.html is opened from
disk (file://) fetch is blocked, so app.js carries a copy of the same data.
Run this after every change to data/trainers.json:

    python tools/sync-site-fallback.py
"""
import json
import os
import re
import sys

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
data_path = os.path.join(root, "data", "trainers.json")
js_path = os.path.join(root, "assets", "js", "app.js")

with open(data_path, encoding="utf-8-sig") as f:
    data = json.load(f)
blob = json.dumps(data, ensure_ascii=False, indent=2).replace("\n", "\n    ")

with open(js_path, encoding="utf-8", newline="") as f:
    js = f.read()

pattern = re.compile(r"(/\* FALLBACK-DATA-START \*/).*?(/\* FALLBACK-DATA-END \*/)", re.S)
if not pattern.search(js):
    sys.exit("FALLBACK-DATA markers not found in assets/js/app.js")
js = pattern.sub(lambda m: m.group(1) + blob + m.group(2), js)

with open(js_path, "w", encoding="utf-8", newline="") as f:
    f.write(js)
print("fallback updated:", len(data), "games")
