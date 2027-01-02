#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/index.html, install/, try/ and manual/ from their middles in web/pages/: one head, one menu, one foot.
--check: are they current?"""
import pathlib, sys
R = pathlib.Path(__file__).resolve().parents[1]
NAV = [("install", "INSTALL"), ("try", "TRY"), ("manual", "MANUAL")]
PAGES = {
    "": ("Carpincho, for the FM-1", "An instrument you steer, for the M-VAVE FM-1. One animal, one pond: where it swims is the harmony."),
    "install": ("Install Carpincho on the FM-1", "Install Carpincho on the M-VAVE FM-1 from the browser, over USB."),
    "try": ("Try Carpincho", "Steer it in the browser: the firmware's own code, its panel, its screen and its sound."),
    "manual": ("Carpincho's manual", "Every page, knob and key of Carpincho, for the M-VAVE FM-1.")}
bad = 0
for p, (title, desc) in PAGES.items():
    up = "../" if p else ""
    nav = "".join(f'<a href="{up}{q}/"{" aria-current=page" if q == p else ""}>{n}</a>' for q, n in NAV) + '<a href="https://github.com/Rastapopolix/carpincho">SOURCE</a><button type="button" id="theme">DAY</button>'
    h = f'''<!DOCTYPE html>
<!-- made by tools/site.py from web/pages/{p or "home"}.html -->
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{title}</title>
<meta name="description" content="{desc}">
<link rel="icon" href="{up}img/icon.svg" type="image/svg+xml">
<link rel="icon" href="{up}img/icon.png" type="image/png" sizes="32x32">
<link rel="apple-touch-icon" href="{up}img/icon-180.png">
<meta property="og:title" content="{title}">
<meta property="og:description" content="{desc}">
<meta property="og:image" content="https://rastapopolix.github.io/carpincho/img/og.png">
<script src="{up}theme.js"></script>
<link rel="stylesheet" href="{up}style.css">
</head>
<body>
<div class="wrap">
<header class="top"><a class="brand" href="{up or "./"}"><img src="{up}img/brand.svg" width="32" height="32" alt="">CARPINCHO</a><nav aria-label="Pages">{nav}</nav></header>
<main>
{(R / "web/pages" / ((p or "home") + ".html")).read_text().strip().replace("@UP@", up)}
</main>
<footer><div class="by"><img src="{up}img/mark.png" alt="The maker's mark: a herdboy plays his flute on an ox that wades home"><div><p class="px">BY <a href="https://rastapopolix.github.io/about.html">THEO DAINIS</a></p><p>Coded by Claude; designed with love and an obsessive attention to detail. GPL-3.0. On <a href="https://github.com/Rastapopolix/tessera">Tessera</a>'s FM-1 platform, which comes from Melodee and Felucca.</p><p>Inspired by Laurie Spiegel's Music Mouse (1986), whose idea it is to steer harmony with one pointer, and by <a href="https://norns.community/mouse">mouse</a> for monome norns by cfd90. No connection with either, or with monome, Mannequins or M-VAVE.</p></div></div></footer>
</div>
</body>
</html>
'''
    f = R / "docs" / p / "index.html"; f.parent.mkdir(parents=True, exist_ok=True)
    if "--check" in sys.argv: bad |= not f.exists() or f.read_text() != h
    else: f.write_text(h)
sys.exit("tools/site.py: docs/ is out of date" if bad else 0)
