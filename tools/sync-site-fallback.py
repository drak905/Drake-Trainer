#!/usr/bin/env python3
"""Copy data/trainers.json into the offline fallback inside assets/js/app.js.

Run after every change to data/trainers.json:
    python tools/sync-site-fallback.py
"""
import json
import os
import sys

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
data_path = os.path.join(root, "data", "trainers.json")
js_path = os.path.join(root, "assets", "js", "app.js")

with open(data_path, encoding="utf-8-sig") as f:
    data = json.load(f)
blob = json.dumps(data, ensure_ascii=False, indent=2).replace("\n", "\n    ")

with open(js_path, encoding="utf-8", newline="") as f:
    js = f.read()

start_tok = "return /* FALLBACK-DATA-START */"
end_tok = "/* FALLBACK-DATA-END */;"
s = js.find(start_tok)
e = js.find(end_tok, s + len(start_tok)) if s != -1 else -1
if s == -1 or e == -1 or js.count(start_tok) != 1 or js.count(end_tok) != 1:
    sys.exit("Expected exactly one FALLBACK-DATA marker pair in assets/js/app.js")

new_js = js[:s + len(start_tok)] + blob + js[e:]
with open(js_path, "w", encoding="utf-8", newline="") as f:
    f.write(new_js)
print("fallback updated:", len(data), "games")