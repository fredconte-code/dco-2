#!/usr/bin/env python3
# Copyright (c) 2026 Conte Audio Lab
"""The page's panel from the owner's drawing (brand/panel-dco2.jpg in the material folder): the drawing itself, with
what moves taken out (fader caps, levers, lit LEDs, the envelope's curve: the page draws them over it) and what
DCO-2 has otherwise lettered in (eight GROUP keys for its banks A..H, COMPARE, four ENV MODE positions, knobs for
the parameters the drawing has no place for, DCO-2 for the JU-2's name), and the moving parts as sprites.

  panel_art.py PANEL_JPG WEB_DIR     writes WEB_DIR/panel.jpg and WEB_DIR/parts/*.png

Coordinates are the drawing's pixels (2720 x 1530); the page's are the same less the crop's origin (CROP).
"""
from __future__ import annotations

import argparse
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont, ImageStat

CROP = (20, 30, 2700, 1400)
SILK = (226, 226, 230)
SCALE = (200, 200, 204)
# the drawing's lettering, as the JU-2's panel: Helvetica (Neue) Medium, its labels condensed to 90 %
FONT = "/System/Library/Fonts/HelveticaNeue.ttc"
FACES = {"regular": 0, "bold": 1, "medium": 10}
CONDENSE = 0.9
PLAIN_LOW = (1745, 960, 1915, 1260)     # plain panel under the LFO
PLAIN_HIGH = (1594, 278, 1668, 462)     # plain panel between GROUP and BANK
PLAIN_FOOT = (300, 1312, 900, 1352)     # the footer's strip

# faders: their slot's x and their cap's white line in the drawing; each cap is covered with the same rows of the
# fader of its tier whose cap is farthest from it
TOP_TIER = {665: 904, 749: 777, 1095: 778, 1221: 705, 1321: 778, 1546: 778, 1788: 670, 1876: 905, 2352: 778, 2482: 778}
LOW_TIER = {665: 1141, 749: 1246, 1221: 1246, 1307: 1141}
KNOB = (1651, 1196)                     # VCA's knob, the one every knob is cloned from
ENV_GRAPH = (1976, 638, 2306, 934)      # the envelope's graph, inside its frame


def font(size: int, face: str = "medium") -> ImageFont.FreeTypeFont:
    return ImageFont.truetype(FONT, size, index=FACES[face])


def feathered(w: int, h: int, feather: int) -> Image.Image:
    m = Image.new("L", (w, h), 0)
    ImageDraw.Draw(m).rectangle((feather, feather, w - 1 - feather, h - 1 - feather), fill=255)
    return m.filter(ImageFilter.GaussianBlur(feather / 2)) if feather else m


def round_mask(w: int, h: int, r: float, feather: float) -> Image.Image:
    m = Image.new("L", (w, h), 0)
    cx, cy = w / 2, h / 2
    ImageDraw.Draw(m).ellipse((cx - r + feather, cy - r + feather, cx + r - feather, cy + r - feather), fill=255)
    return m.filter(ImageFilter.GaussianBlur(feather / 2))


def gray(im: Image.Image) -> float:
    return sum(ImageStat.Stat(im).median) / 3


def level(piece: Image.Image, im: Image.Image, box: tuple[int, int, int, int]) -> Image.Image:
    """piece brightened or darkened to the panel around box (medians, so lettering near it does not count)"""
    x0, y0, x1, y1 = box
    ring = [im.crop(b) for b in ((x0, y0 - 6, x1, y0), (x0, y1, x1, y1 + 6), (x0 - 6, y0, x0, y1), (x1, y0, x1 + 6, y1))]
    want = sum(gray(r) for r in ring) / len(ring)
    have = gray(piece)
    return piece if have <= 0 else piece.point(lambda v: min(255, round(v * want / have)))


def fill(im: Image.Image, box: tuple[int, int, int, int], plain: tuple[int, int, int, int], feather: int = 6) -> None:
    """box painted over with plain panel, tiled from the plain patch, matched in brightness, its edges feathered"""
    x0, y0, x1, y1 = box
    w, h = x1 - x0, y1 - y0
    src = im.crop(plain)
    piece = Image.new("RGB", (w, h))
    for ty in range(0, h, src.height):
        for tx in range(0, w, src.width):
            piece.paste(src, (tx, ty))
    im.paste(level(piece, im, box), (x0, y0), feathered(w, h, feather))


def move(im: Image.Image, box: tuple[int, int, int, int], dx: int, dy: int, feather: int = 4,
         match: bool = True) -> None:
    """box painted over with the panel dx, dy away from it (plain panel next to it, the same grain), matched in
    brightness unless it is the same part"""
    x0, y0, x1, y1 = box
    piece = im.crop((x0 + dx, y0 + dy, x1 + dx, y1 + dy))
    im.paste(level(piece, im, box) if match else piece, (x0, y0), feathered(x1 - x0, y1 - y0, feather))


def aligned(im: Image.Image, box: tuple[int, int, int, int], dx: int, dy: int) -> tuple[int, int]:
    """dx, dy nudged by up to 3 pixels to where the rows over and under box line up best with it"""
    x0, y0, x1, y1 = box
    g = im.convert("L")
    ref = [g.crop((x0, y0 - 24, x1, y0)), g.crop((x0, y1, x1, y1 + 24))]

    def err(ex: int, ey: int) -> float:
        out = 0.0
        for r, top in zip(ref, (y0 - 24, y1)):
            d = g.crop((x0 + ex, top + ey, x1 + ex, top + ey + 24))
            out += sum(ImageStat.Stat(ImageChops.difference(r, d)).mean)
        return out

    return min(((dx + i, dy + j) for i in range(-3, 4) for j in range(-3, 4)), key=lambda e: err(*e))


def text(im: Image.Image, xy: tuple[float, float], s: str, size: int = 20, anchor: str = "mm",
         color: tuple[int, int, int] = SILK, face: str = "medium", condense: float = CONDENSE) -> None:
    """s lettered with its capitals' middle at y, its middle (anchor mm) or its left end (lm) at x"""
    f = font(size, face)
    x0, y0, x1, y1 = f.getbbox(s, anchor="ls")
    layer = Image.new("L", (x1 - x0 + 4, y1 - y0 + 4), 0)
    ImageDraw.Draw(layer).text((2 - x0, 2 - y0), s, font=f, fill=255, anchor="ls")
    layer = layer.resize((max(1, round(layer.width * condense)), layer.height), Image.Resampling.LANCZOS)
    cap = f.getbbox("H", anchor="ls")
    mid = 2 - y0 + (cap[1] + cap[3]) / 2
    left = xy[0] - (layer.width / 2 if anchor[0] == "m" else 2 * condense)
    im.paste(Image.new("RGB", layer.size, color), (round(left), round(xy[1] - mid)), layer)


def circle(piece: Image.Image) -> Image.Image:
    out = piece.convert("RGBA")
    out.putalpha(round_mask(piece.width, piece.height, piece.width / 2, 1.5))
    return out


def parts(im: Image.Image) -> dict[str, Image.Image]:
    """the moving parts, cut from the drawing before it is changed"""
    return {
        "cap": im.crop((1073, 755, 1118, 802)),              # a fader's cap, its white line at 23
        "volume-cap": im.crop((131, 1011, 168, 1086)),       # VOLUME's ribbed cap, its line at 38
        "lever": im.crop((905, 1110, 938, 1153)),            # a lever switch's lever, centred at 21
        "knob-cap": circle(im.crop((1621, 1166, 1682, 1227))),   # the knob's cap with its pointer, up
        "led-on": circle(im.crop((542, 712, 573, 743))),
        "key-red": im.crop((1514, 1192, 1581, 1236)),        # the red key: a dark key turned on
        "dial": circle(im.crop((133, 246, 420, 533))),       # the alpha dial
    }


def clean_faders(im: Image.Image) -> None:
    src = im.copy()
    for tier in (TOP_TIER, LOW_TIER):
        for x, line in tier.items():
            donor = max(tier, key=lambda d: abs(tier[d] - line))
            box = (x - 36, line - 36, x + 36, line + 36)
            dx, dy = aligned(src, box, donor - x, 0)
            piece = src.crop((box[0] + dx, box[1] + dy, box[2] + dx, box[3] + dy))
            im.paste(piece, box[:2], feathered(72, 72, 5))
    move(im, (124, 1004, 174, 1092), *aligned(im, (124, 1004, 174, 1092), 0, -110), 4, match=False)   # VOLUME


def clean_levers(im: Image.Image) -> None:
    for x, y in ((921, 1131), (1392, 1131), (1631, 780)):
        move(im, (x - 16, y - 22, x + 16, y + 22), 0, -44, 3)


def leds_off(im: Image.Image) -> None:
    """the lit LEDs, glow and all, as an unlit one of their row"""
    for (x, y), (ux, uy) in (((346, 671), (272, 671)), ((557, 727), (557, 671)), ((828, 727), (828, 671)),
                             ((828, 782), (828, 671))):
        off = im.crop((ux - 20, uy - 20, ux + 20, uy + 20))
        im.paste(off, (x - 20, y - 20), round_mask(40, 40, 20, 5))


def clean_envelope(im: Image.Image) -> None:
    """the curve out of the envelope's graph: each column its median, so its grid lines stay and the curve goes"""
    x0, y0, x1, y1 = ENV_GRAPH
    graph = im.crop(ENV_GRAPH)
    clean = Image.new("RGB", graph.size)
    for x in range(graph.width):
        col = graph.crop((x, 0, x + 1, graph.height))
        clean.paste(tuple(round(v) for v in ImageStat.Stat(col).median), (x, 0, x + 1, graph.height))
    im.paste(clean, (x0, y0), feathered(x1 - x0, y1 - y0, 2))


def knob(im: Image.Image, kit: Image.Image, cx: int, cy: int, label: str, label_y: int, top: int) -> None:
    """a knob as VCA's, its label over it and its scale under it"""
    im.paste(kit, (cx - kit.width // 2, cy - kit.height // 2), round_mask(kit.width, kit.height, 50, 6))
    text(im, (cx, label_y), label)
    text(im, (cx - 31, cy + 50), "0", 15, color=SCALE, face="regular")
    text(im, (cx + 33, cy + 50), str(top), 15, color=SCALE, face="regular")


def head(im: Image.Image) -> None:
    # the display's silkscreen: DCO-2 for JU-2 (this line is not condensed)
    jb = font(19).getbbox("JU-2")
    x = 1023 - (jb[2] - jb[0])                               # where the drawing's JU-2 starts (its line ends at 1023)
    move(im, (x - 3, 289, 1034, 314), 0, -24, 3)
    text(im, (x, 301), "DCO-2", 19, anchor="lm", color=(228, 232, 238), condense=1.0)
    # the dial: DIAL
    move(im, (176, 536, 376, 572), 0, 40, 5)
    text(im, (276, 553), "DIAL", 19)
    # GROUP: eight keys, A..H, for the banks
    tall = im.crop((1352, 330, 1397, 456))
    fill(im, (1222, 284, 1592, 462), PLAIN_HIGH, 3)
    for i in range(8):
        x = 1244 + i * 43
        im.paste(tall, (x, 330), feathered(tall.width, tall.height, 1))
        text(im, (x + tall.width / 2, 308), "ABCDEFGH"[i], 20)
    # COMPARE on BANK's ninth key
    text(im, (2566, 307), "COMPARE", 17, color=(40, 40, 44), face="bold")
    # NUMBER's second functions (the JU-2's cartridge): none here
    band = im.crop((2130, 452, 2560, 494))
    im.paste(band, (1666, 452))


def dco(im: Image.Image, kit: Image.Image) -> None:
    # RANGE: four positions, 4' 8' 16' 32' (the drawing has five, the third 8' again)
    move(im, (530, 876, 616, 912), 0, 52, 4)                # the fifth row
    move(im, (568, 762, 616, 852), 0, 150, 4)               # the third and fourth labels
    for y, s in ((782, "16'"), (838, "32'")):
        text(im, (578, y), s, 19, anchor="lm")
    # WAVEFORM: the fourth row the sub-oscillator's level
    move(im, (842, 822, 1012, 854), 0, 118, 4)
    text(im, (882, 838), "Sub level", 19, anchor="lm", face="regular")
    # the bottom faders: PWM depth and PWM rate
    fill(im, (620, 952, 800, 1002), PLAIN_LOW, 4)
    for x, s in ((665, "depth"), (749, "rate")):
        text(im, (x, 967), "PWM", 20)
        text(im, (x, 988), s, 20, face="regular")
    # BEND and AFTER (aftertouch) knobs, under RANGE
    knob(im, kit, 567, 1062, "BEND", 978, 12)
    knob(im, kit, 567, 1200, "AFTER", 1138, 15)
    # ENV MODE: four positions
    fill(im, (939, 1050, 1017, 1212), PLAIN_LOW, 4)
    for i, s in enumerate(("ENV", "ENV INV", "ENV DYN", "INV DYN")):
        text(im, (945, 1072 + 40 * i), s, 16, anchor="lm")


def vcf(im: Image.Image, kit: Image.Image) -> None:
    move(im, (1376, 955, 1444, 979), 0, -35, 3)             # "KEY" off its ENV MODE
    fill(im, (1410, 1050, 1476, 1212), PLAIN_LOW, 4)
    for i, s in enumerate(("ENV", "ENV INV", "ENV DYN", "DYN")):
        text(im, (1416, 1072 + 40 * i), s, 16, anchor="lm")
    # KEY (follow) and AFTER knobs, beside RESONANCE
    knob(im, kit, 1418, 690, "KEY", 607, 15)
    knob(im, kit, 1418, 852, "AFTER", 785, 15)


def vca(im: Image.Image) -> None:
    # ENV MODE as ENV or ENV DYN (GATE is its key); its chorus key gone (CHORUS's On/Off is it); the knob AFTER
    fill(im, (1648, 700, 1700, 862), PLAIN_LOW, 4)
    text(im, (1655, 720), "ENV", 16, anchor="lm")
    text(im, (1655, 840), "ENV DYN", 16, anchor="lm")
    fill(im, (1500, 1158, 1594, 1244), PLAIN_LOW, 5)
    fill(im, (1592, 1094, 1712, 1140), PLAIN_LOW, 4)
    text(im, (1651, 1107), "AFTER", 20)
    text(im, (1651, 1128), "TOUCH", 20)


def foot(im: Image.Image) -> None:
    fill(im, (2270, 596, 2306, 619), PLAIN_LOW, 3)          # the envelope: no L4
    fill(im, (980, 1314, 1700, 1350), PLAIN_FOOT, 4)
    text(im, (1340, 1332), "M-VAVE FM-1  //  DCO-2 SYNTHESIZER EDITOR", 22, color=(196, 196, 200))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("panel", type=Path)
    ap.add_argument("web_dir", type=Path)
    args = ap.parse_args()
    im = Image.open(args.panel).convert("RGB")
    if im.size != (2720, 1530):
        raise SystemExit(f"{args.panel}: {im.size}, the drawing is 2720 x 1530")
    cut = parts(im)
    kit = im.crop((KNOB[0] - 52, KNOB[1] - 52, KNOB[0] + 52, KNOB[1] + 52))
    clean_faders(im)
    clean_levers(im)
    leds_off(im)
    clean_envelope(im)
    head(im)
    dco(im, kit)
    vcf(im, kit)
    vca(im)
    foot(im)
    out = args.web_dir
    (out / "parts").mkdir(parents=True, exist_ok=True)
    im.crop(CROP).save(out / "panel.jpg", quality=86, optimize=True, progressive=True)
    for name, piece in cut.items():
        piece.save(out / "parts" / f"{name}.png", optimize=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
