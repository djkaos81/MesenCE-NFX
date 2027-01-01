#!/usr/bin/env python3
"""web/build.py PLAYER.js GAMES.json OUT [--title T] [--source TEXT] [--papers FILE ...] [--files] : one page with the player and the games inside.  SPDX-License-Identifier: GPL-3.0-or-later
GAMES.json: [{"file": "GAME.NES", "title": "...", "kind": "...", "keys": "...", "warn": "a warning of this game alone, may be missing"}], files beside it.  Without --files everything is in one file that also opens from the disk;
with --files OUT is a folder with index.html and the games beside it, for a web server."""
import argparse, base64, gzip, html, json, pathlib, shutil
a = argparse.ArgumentParser(); a.add_argument("player"); a.add_argument("games"); a.add_argument("out"); a.add_argument("--title", default="Cartridge Player"); a.add_argument("--source", default=""); a.add_argument("--papers", nargs="*", default=[], help="text files shown at the foot of the page: credits, licenses"); a.add_argument("--files", action="store_true"); o = a.parse_args()
here = pathlib.Path(__file__).resolve().parent; g = json.load(open(o.games)); base = pathlib.Path(o.games).parent; out = pathlib.Path(o.out)
if o.files: out.mkdir(parents=True, exist_ok=True)
for x in g:
    f = base / x["file"]
    x["name"] = f.stem
    if o.files: shutil.copy(f, out / f.name); x["file"] = f.name
    else: x["data"] = base64.b64encode(gzip.compress(f.read_bytes(), 9, mtime=0)).decode(); del x["file"]
s = (here / "page.html").read_text()
pp = "".join(f"<details class=\"dim\"><summary>{html.escape(pathlib.Path(f).stem.replace('-', ' ').capitalize())}</summary><pre>{html.escape(pathlib.Path(f).read_text())}</pre></details>\n" for f in o.papers)
for k, v in (("PAPERS", pp), ("TITLE", o.title), ("SOURCE", o.source), ("PLAYER", pathlib.Path(o.player).read_text().replace("</script", "<\\/script")), ("GAMES", json.dumps(g).replace("</", "<\\/"))): s = s.replace(f"@{k}@", v)
p = out / "index.html" if o.files else out; p.write_text(s); print(p, p.stat().st_size)
