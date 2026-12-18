#!/usr/bin/env python3
# Copyright (c) 2026 Conte Audio Lab
"""DCO-2's eight banks (tools/banks/bank_a.py .. bank_h.py, 64 tones each): written as C for the firmware (engine/aj_tones.c: the banks the build gives, A the ROM's presets
instead when a ROM is loaded) and as JSON for the page (web/banks/bank-a.json .. bank-h.json and their index.json).

  gen_tones.py ENGINE_C WEB_DIR
"""
from __future__ import annotations

import argparse
import importlib
import json
import sys
from dataclasses import dataclass
from pathlib import Path

from tone_kit import NAME_LEN, values

LETTERS = "abcdefgh"
BANKS_DIR = Path(__file__).resolve().parent / "banks"


@dataclass(frozen=True)
class Bank:
    letter: str
    title: str
    theme: str
    tones: list[tuple[str, list[int]]]


def checked(letter: str) -> Bank:
    """bank_LETTER.py's tones, every value and name checked, 64 of them with no name twice"""
    if str(BANKS_DIR) not in sys.path:
        sys.path.insert(0, str(BANKS_DIR))
    m = importlib.import_module(f"bank_{letter}")
    tones = [(name, values(name, tone)) for name, tone in m.TONES]
    if len(tones) != 64:
        raise SystemExit(f"bank {letter.upper()}: {len(tones)} tones, a bank has 64")
    names = [n for n, _ in tones]
    twice = sorted({n for n in names if names.count(n) > 1})
    if twice:
        raise SystemExit(f"bank {letter.upper()}: names used twice: {', '.join(twice)}")
    return Bank(letter.upper(), m.TITLE, m.THEME, tones)


def all_banks() -> list[Bank]:
    return [checked(letter) for letter in LETTERS]


def render_c(banks: list[Bank]) -> str:
    out = [
        "/* Copyright (c) 2026 Conte Audio Lab */\n",
        "/* DCO-2's banks (tools/gen_tones.py writes this file from tools/banks/; edit those) */\n",
        '#include "aj_tables.h"\n\n',
        "const aj_program_t AJ_OWN_BANKS[AJ_OWN_NBANKS][AJ_TONES] = {\n",
    ]
    for b in banks:
        out.append(f"    {{   /* {b.letter}: {b.title} */\n")
        out += [f'        {{{{{", ".join(map(str, v))}}}, "{n.ljust(NAME_LEN)}"}},\n' for n, v in b.tones]
        out.append("    },\n")
    out.append("};\n")
    return "".join(out)


def render_json(b: Bank) -> str:
    return json.dumps({"format": 1, "letter": b.letter, "title": b.title, "theme": b.theme,
                       "tones": [{"name": n, "values": v} for n, v in b.tones]}, indent=1) + "\n"


def render_index(banks: list[Bank]) -> str:
    return json.dumps([{"letter": b.letter, "title": b.title, "theme": b.theme,
                        "file": f"bank-{b.letter.lower()}.json"} for b in banks], indent=1) + "\n"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("engine_c", type=Path)
    ap.add_argument("web_dir", type=Path)
    a = ap.parse_args()
    banks = all_banks()
    a.engine_c.write_text(render_c(banks))
    a.web_dir.mkdir(parents=True, exist_ok=True)
    for b in banks:
        (a.web_dir / f"bank-{b.letter.lower()}.json").write_text(render_json(b))
    (a.web_dir / "index.json").write_text(render_index(banks))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
