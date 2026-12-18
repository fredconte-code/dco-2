# Copyright (c) 2026 Conte Audio Lab
"""The own tables and tones: their shape, and that the generated C, JSON and page assets are up to date with their
sources."""
from __future__ import annotations

import itertools
import json
import math
import unittest
from pathlib import Path

import gen_tables
import gen_tones
import web_assets
from tone_kit import PARAMETERS

FIRMWARE = Path(__file__).resolve().parent.parent


class Tables(unittest.TestCase):
    def test_time_rises_and_keeps_the_fade_moving(self) -> None:
        k = gen_tables.time_table()
        self.assertEqual(len(k), 128)
        self.assertTrue(all(gen_tables.K_MIN <= v <= 0xFFFF for v in k))
        self.assertTrue(all(a <= b for a, b in itertools.pairwise(k)), "a higher setting is never faster")

    def test_curve_and_porta(self) -> None:
        c, p = gen_tables.curve_table(), gen_tables.porta_table()
        self.assertEqual((len(c), len(p)), (128, 128))
        self.assertEqual((c[0], c[127]), (0, 127))
        self.assertTrue(all(a <= b for a, b in itertools.pairwise(c)))
        self.assertTrue(all(1 <= v <= 255 for v in p))
        self.assertTrue(all(a >= b for a, b in itertools.pairwise(p)), "a higher setting glides slower")

    def test_words_are_equal_tempered(self) -> None:
        words, slopes = gen_tables.word_tables()
        self.assertEqual((len(words), len(slopes)), (gen_tables.SEMITONES, gen_tables.SEMITONES))
        def ideal(n: int) -> float:
            return gen_tables.A4_WORD * 2 ** ((n - gen_tables.A4_INDEX) / 12)

        for n in range(len(words)):
            self.assertLessEqual(abs(words[n] - ideal(n)), 0.5, n)
            self.assertEqual(slopes[n], round(ideal(n + 1)) - words[n], n)
        self.assertLess(abs(1200 * math.log2(words[-1] / words[-13]) - 1200), 0.1)

    def test_generated_c_is_up_to_date(self) -> None:
        self.assertEqual((FIRMWARE / "engine/aj_tables.c").read_text(), gen_tables.render(),
                         "run tools/gen_tables.py engine/aj_tables.c")


class Tones(unittest.TestCase):
    def test_banks_are_valid(self) -> None:
        banks = gen_tones.all_banks()
        self.assertEqual([b.letter for b in banks], list("ABCDEFGH"))
        for b in banks:
            self.assertEqual(len(b.tones), 64, b.letter)
            for name, v in b.tones:
                self.assertEqual(len(v), len(PARAMETERS), name)
                self.assertTrue(all(0 <= x <= top for x, (_, top) in zip(v, PARAMETERS, strict=True)), name)

    def test_generated_files_are_up_to_date(self) -> None:
        banks = gen_tones.all_banks()
        hint = "run tools/gen_tones.py engine/aj_tones.c web/banks"
        self.assertEqual((FIRMWARE / "engine/aj_tones.c").read_text(), gen_tones.render_c(banks), hint)
        web = FIRMWARE / "web/banks"
        self.assertEqual((web / "index.json").read_text(), gen_tones.render_index(banks), hint)
        for b in banks:
            page = web / f"bank-{b.letter.lower()}.json"
            self.assertEqual(page.read_text(), gen_tones.render_json(b), hint)
            self.assertEqual(len(json.loads(page.read_text())["tones"]), 64)


class WebAssets(unittest.TestCase):
    def test_lcd_font_is_up_to_date(self) -> None:
        web, hint = FIRMWARE / "web", "run tools/web_assets.py web"
        self.assertEqual((web / "lcdfont.mjs").read_text(), web_assets.lcd_font(), hint)


if __name__ == "__main__":
    unittest.main()
