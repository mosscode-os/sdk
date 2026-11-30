#!/usr/bin/env python3
"""
Draws the badge from assets/citizen.bin and assets/fonts.bin like the app
does, as a PNG in the four panel levels. Checks the asset formats and helps
with the layout without a device.

    tools/preview.py OUT.png [--name NAME] [--parts B,H,M,N,E] [--all OUT2.png]

A part index past the last part of its kind leaves that part out.
"""
import argparse
import os
import struct

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ASSETS = os.path.join(os.path.dirname(HERE), "assets")
W, H = 480, 800
GREY = {0: 0x00, 1: 0x55, 2: 0xAA, 3: 0xFF}  # panel levels
BLACK, DARK, LIGHT, WHITE = 0, 1, 2, 3

# Layout, the same numbers as namebadge.c.
MARGIN = 16
HEAD_Y = 14            # logo and "MODEL_ CITIZENS"
AV_Y = 84              # top of the avatar area (the frame starts lower)
GAP = 14
NAME_H = 132           # white box with the name
def load_citizen():
    b = open(os.path.join(ASSETS, "citizen.bin"), "rb").read()
    assert b[:4] == b"CZN1"
    n, aw, ah, fx, fy, fpx = struct.unpack_from("<HHHHHH", b, 4)
    parts = []
    for i in range(n):
        slot, idx, x, y, w, h, _, off, size, name = struct.unpack_from("<BBhhHHHII12s", b, 16 + 32 * i)
        parts.append(dict(slot=slot, idx=idx, x=x, y=y, w=w, h=h, data=b[off:off + size],
                          name=name.rstrip(b"\0").decode()))
    return dict(w=aw, h=ah, frame_y=fy, frame_px=fpx, parts=parts)


def load_fonts():
    b = open(os.path.join(ASSETS, "fonts.bin"), "rb").read()
    assert b[:4] == b"FNT1"
    (n,) = struct.unpack_from("<H", b, 4)
    fonts = {}
    for i in range(n):
        fid, px, asc, desc, count, _, toff, _ = struct.unpack_from("<BBBBHHII", b, 8 + 16 * i)
        gl = {}
        for j in range(count):
            code, w, h, x0, y0, adv, _, off = struct.unpack_from("<HBBbbBBI", b, toff + 12 * j)
            gl[code] = (w, h, x0, y0, adv, b[off:off + ((w + 7) // 8) * h])
        fonts[fid] = dict(px=px, ascent=asc, descent=desc, glyphs=gl)
    return fonts


class Screen:
    def __init__(self):
        self.px = [[BLACK] * W for _ in range(H)]

    def rect(self, x, y, w, h, v):
        for yy in range(max(0, y), min(H, y + h)):
            for xx in range(max(0, x), min(W, x + w)):
                self.px[yy][xx] = v

    def part(self, ox, oy, p, colour=None):
        data, i = p["data"], 0
        for y in range(p["h"]):
            x = 0
            while x < p["w"]:
                v, n = data[i] >> 6, (data[i] & 63) + 1
                i += 1
                if v:
                    for k in range(n):
                        xx, yy = ox + p["x"] + x + k, oy + p["y"] + y
                        if 0 <= xx < W and 0 <= yy < H:
                            self.px[yy][xx] = colour if colour is not None else v - 1 if v == 1 else v
                x += n

    @staticmethod
    def glyph(font, c):
        g = font["glyphs"]
        return g.get(ord(c)) or g.get(ord("?")) or (0, 0, 0, 0, 0, b"")

    def text_width(self, font, s):
        return sum(self.glyph(font, c)[4] for c in s)

    def text(self, font, s, x, y, v):
        for c in s:
            w, h, x0, y0, adv, bits = self.glyph(font, c)
            stride = (w + 7) // 8
            for yy in range(h):
                for xx in range(w):
                    if bits[yy * stride + (xx >> 3)] & (0x80 >> (xx & 7)):
                        X, Y = x + x0 + xx, y + y0 + yy
                        if 0 <= X < W and 0 <= Y < H:
                            self.px[Y][X] = v
            x += adv

    def png(self, path):
        img = Image.new("L", (W, H))
        img.putdata([GREY[v] for row in self.px for v in row])
        img.save(path)


def level(v):
    """Asset level (1 black, 2 grey, 3 white) -> panel level."""
    return {1: BLACK, 2: LIGHT, 3: WHITE}[v]


def text_top(s, font, text):
    """Smallest glyph top of a text, to place it by its ink."""
    return min((s.glyph(font, c)[3] for c in text if s.glyph(font, c)[1]), default=0)


def text_bottom(s, font, text):
    return max((s.glyph(font, c)[3] + s.glyph(font, c)[1] for c in text if s.glyph(font, c)[1]), default=0)


def centered(s, font, text, top, v, x0=0, w=W):
    """Draws text centred in [x0, x0 + w) with its ink starting at top; returns the ink bottom."""
    tw = s.text_width(font, text)
    t = text_top(s, font, text)
    s.text(font, text, x0 + (w - tw) // 2, top - t, v)
    return top + text_bottom(s, font, text) - t


def draw_badge(cz, fonts, choice, name):
    s = Screen()
    # Header: logo and the motto.
    logo = [q for q in cz["parts"] if q["slot"] == 7][0]
    s.part(MARGIN - logo["x"], HEAD_Y - logo["y"], logo, LIGHT)
    f = fonts[8]
    motto = "MODEL_ CITIZENS"
    t = text_top(s, f, motto)
    hb = text_bottom(s, f, motto)
    s.text(f, motto, MARGIN + logo["w"] + 14, HEAD_Y + (logo["h"] - (hb - t)) // 2 - t, WHITE)
    # Avatar in its frame (light grey square, open at the top like in the creator).
    size = cz["w"]
    ax = (W - size) // 2
    fy, fpx = AV_Y + cz["frame_y"], cz["frame_px"]
    s.rect(ax, fy, size, fpx, LIGHT)
    s.rect(ax, fy, fpx, size, LIGHT)
    s.rect(ax + size - fpx, fy, fpx, size, LIGHT)
    s.rect(ax, fy + size - fpx, size, fpx, LIGHT)
    for slot in range(5):
        parts = [q for q in cz["parts"] if q["slot"] == slot]
        if choice[slot] >= len(parts):  # "nichts": no part of this kind
            continue
        p = parts[choice[slot]]
        data, i = p["data"], 0
        for y in range(p["h"]):
            x = 0
            while x < p["w"]:
                v, n = data[i] >> 6, (data[i] & 63) + 1
                i += 1
                if v:
                    for k in range(n):
                        s.px[AV_Y + p["y"] + y][ax + p["x"] + x + k] = level(v)
                x += n
    # "HELLO", "my name is" and the name, from the bottom up.
    by = H - MARGIN - NAME_H
    s.rect(MARGIN, by, W - 2 * MARGIN, NAME_H, WHITE)
    for fid in (1, 2, 3, 4, 5):
        nf = fonts[fid]
        if s.text_width(nf, name) <= W - 2 * MARGIN - 32:
            break
    nh = text_bottom(s, nf, "Hg") - text_top(s, nf, "H")
    centered(s, nf, name, by + (NAME_H - nh) // 2, BLACK)
    f = fonts[6]
    mh = text_bottom(s, f, "my name is") - text_top(s, f, "my name is")
    my_top = by - GAP - mh
    centered(s, f, "my name is", my_top, WHITE)
    hf = fonts[0]
    hh = text_bottom(s, hf, "HELLO") - text_top(s, hf, "HELLO")
    av_bottom = fy + size
    hello_top = av_bottom + (my_top - GAP // 2 - av_bottom - hh) // 2
    centered(s, hf, "HELLO", hello_top, LIGHT)
    return s


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
    ap.add_argument("--name", default="Mossi")
    ap.add_argument("--parts", default="3,3,8,3,9")
    ap.add_argument("--all")
    a = ap.parse_args()
    cz, fonts = load_citizen(), load_fonts()
    choice = [int(t) for t in a.parts.split(",")]
    draw_badge(cz, fonts, choice, a.name).png(a.out)
    if a.all:
        # Every part of every slot on its own, to check positions and colours.
        tiles = []
        for slot in range(5):
            for q in [q for q in cz["parts"] if q["slot"] == slot]:
                c = [3, 3, 8, 3, 9]
                c[slot] = q["idx"]
                tiles.append(draw_badge(cz, fonts, c, q["name"]))
        cols = 10
        rows = (len(tiles) + cols - 1) // cols
        sheet = Image.new("L", (cols * W // 4, rows * H // 4), 128)
        for i, t in enumerate(tiles):
            img = Image.new("L", (W, H))
            img.putdata([GREY[v] for row in t.px for v in row])
            sheet.paste(img.resize((W // 4, H // 4)), ((i % cols) * W // 4, (i // cols) * H // 4))
        sheet.save(a.all)


if __name__ == "__main__":
    main()
