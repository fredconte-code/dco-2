#!/usr/bin/env python3
# Copyright (c) 2026 Conte Audio Lab
"""The page's LCD drawn from the firmware's own table, so the page and the screen are the same: the 5 x 7 character
set as a module (ui/gfx.c FONT_ART).

  web_assets.py WEB_DIR          writes WEB_DIR/lcdfont.mjs
"""
from __future__ import annotations

import argparse
import re
from pathlib import Path

UI = Path(__file__).resolve().parents[1] / "ui"


def grab(pattern: str, src: str, what: str) -> str:
    m = re.search(pattern, src, re.DOTALL)
    if m is None:
        raise SystemExit(f"{what}: no match for {pattern!r}")
    return m.group(1)


def lcd_font() -> str:
    src = (UI / "gfx.c").read_text()
    art = grab(r"FONT_ART\[96\]\[7\]\[6\] = \{(.*?)\n\};", src, "gfx.c")
    glyphs = re.findall(r"\{(\"[.#]{5}\"(?:, \"[.#]{5}\"){6})\}", art)
    if len(glyphs) != 96:
        raise SystemExit(f"gfx.c: {len(glyphs)} glyphs, 96 wanted")
    rows = []
    for g in glyphs:
        bits = [sum(1 << c for c, ch in enumerate(r) if ch == "#") for r in re.findall(r"[.#]{5}", g)]
        rows.append("[" + ",".join(map(str, bits)) + "]")
    lines = ",\n  ".join(", ".join(rows[i:i + 8]) for i in range(0, 96, 8))
    return ("// Copyright (c) 2026 Conte Audio Lab\n"
            "// The LCD's character set, ASCII 32..127, as the FM-1's screen draws it (ui/gfx.c FONT_ART; written by\n"
            "// tools/web_assets.py): seven rows a glyph, bit c the column c from the left.\n"
            f"export const LCD_FONT = [\n  {lines},\n];\n")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("web_dir", type=Path)
    web = ap.parse_args().web_dir
    (web / "lcdfont.mjs").write_text(lcd_font())
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
