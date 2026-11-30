#!/usr/bin/env python3
"""
Builds the assets of the name badge from the 40C3 design package.

    tools/gen_assets.py PACKAGE_DIR [--preview OUT.png]

PACKAGE_DIR is the unpacked 40c3-styleguide-full-latest.zip from
https://events.ccc.de/congress/2026/infos/styleguide/ (artwork CC0, fonts
Jersey 10 under the SIL OFL 1.1 and Hack under MIT/Bitstream Vera).

Writes assets/citizen.bin (avatar parts and the logo, run-length coded in
four levels) and assets/fonts.bin (bitmap fonts, 1 bit per pixel) next to
this folder, with the licences of the fonts and a note on the artwork.
Needs Python 3 with Pillow and rsvg-convert (librsvg).

Part positions on the 1000 x 1000 canvas follow the unofficial citizen
creator by sebastian-tschen (CC0), so the avatars look the same.
"""
import argparse
import io
import os
import re
import shutil
import struct
import subprocess
import sys

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
APP = os.path.dirname(HERE)

# ---- avatar ---------------------------------------------------------------

# Canvas of the creator: a box frame at 110/170, 780 wide, 14 thick, open at
# the top (heads and horns may leave it there).
FRAME_X, FRAME_Y, FRAME_SIZE, FRAME_STROKE = 110, 170, 780, 14
INNER_X = FRAME_X + FRAME_STROKE / 2
INNER_SIZE = FRAME_SIZE - FRAME_STROKE
INNER_Y = FRAME_Y + FRAME_STROKE / 2

BOX_PX = 360                      # outer frame on the device
SCALE = BOX_PX / FRAME_SIZE       # device pixels per canvas unit

# Draw order and the folders of the package.
SLOTS = [("body", "Body"), ("head", "Head"), ("mouth", "Mouth"), ("nose", "Nose"), ("eyes", "Eyes")]
SLOT_LOGO = 7

PLACE_SLOT = {
    "head": dict(x=500, y=500, s=.5),
    "body": dict(x=500, y=850, s=.5),
    "eyes": dict(x=500, y=460, w=300),
    "nose": dict(x=500, y=548, h=80),
    "mouth": dict(x=500, y=630, w=200),
}
PLACE = {
    "Head_Creature": dict(x=490, y=540, s=.5), "Head_Knight": dict(x=500, y=450, s=.5),
    "Head_Triangle": dict(x=500, y=440, s=.5), "Head_Unicorn": dict(x=520, y=500, s=.5),
    "Body_Cape": dict(x=500, y=890, s=.5), "Body_Ghost": dict(x=500, y=890, s=.5),
    "Body_Halfcircle": dict(x=500, y=860, s=.5), "Body_Jacket": dict(x=500, y=870, s=.5),
    "Body_Rectangle": dict(x=500, y=845, s=.5), "Body_Triangle": dict(x=500, y=900, s=.5),
    "Nose1": dict(x=500, y=548, w=120),
}

# Colours of the package -> levels: 0 transparent, 1 black, 2 grey, 3 white.
COLOURS = {(0x03, 0x12, 0x02): 1, (0x75, 0xB5, 0x4B): 2, (0xDF, 0xEE, 0xD5): 3}


def natural_key(name):
    return [int(t) if t.isdigit() else t for t in re.split(r"(\d+)", name)]


def svg_size(text):
    m = re.search(r'viewBox="([-\d.\s]+)"', text)
    v = [float(t) for t in m.group(1).split()]
    return v[2], v[3]


def strip_svg(text):
    """Inner markup and viewBox of an SVG file."""
    text = re.sub(r"<\?xml[^>]*\?>", "", text)
    m = re.search(r"<svg[^>]*>(.*)</svg>", text, re.S)
    return m.group(1)


def render_svg(svg, width, height):
    out = subprocess.run(["rsvg-convert", "-w", str(width), "-h", str(height)], input=svg.encode(),
                         capture_output=True, check=True).stdout
    return Image.open(io.BytesIO(out)).convert("RGBA")


def quantise(img):
    """RGBA -> rows of levels 0..3 (nearest package colour, alpha >= 50 %)."""
    w, h = img.size
    px = img.load()
    cache = {}
    rows = []
    for y in range(h):
        row = []
        for x in range(w):
            r, g, b, a = px[x, y]
            if a < 128:
                row.append(0)
                continue
            v = cache.get((r, g, b))
            if v is None:
                best = min(COLOURS, key=lambda c: (c[0] - r) ** 2 + (c[1] - g) ** 2 + (c[2] - b) ** 2)
                v = cache[(r, g, b)] = COLOURS[best]
            row.append(v)
        rows.append(row)
    return rows


def bbox(rows):
    ys = [y for y, r in enumerate(rows) if any(r)]
    if not ys:
        return None
    xs = [x for r in rows for x, v in enumerate(r) if v]
    return min(xs), ys[0], max(xs) + 1, ys[-1] + 1


def rle(rows, x0, y0, x1, y1):
    """Runs within each row: byte = level << 6 | (length - 1), length 1..64."""
    out = bytearray()
    for y in range(y0, y1):
        r = rows[y][x0:x1]
        i = 0
        while i < len(r):
            v = r[i]
            n = 1
            while i + n < len(r) and r[i + n] == v and n < 64:
                n += 1
            out.append(v << 6 | (n - 1))
            i += n
    return bytes(out)


def place(name, slot, w, h):
    d = PLACE.get(name) or PLACE_SLOT[slot]
    s = d.get("s") or (d["w"] / w if "w" in d else d["h"] / h)
    return d["x"], d["y"], s


def avatar_parts(pkg):
    """Renders every part into the avatar area and returns (entries, top)."""
    parts = []
    for slot, folder in SLOTS:
        files = sorted((f for f in os.listdir(os.path.join(pkg, "Citizen_Creator_Assets", folder))
                        if f.endswith(".svg")), key=natural_key)
        for f in files:
            text = open(os.path.join(pkg, "Citizen_Creator_Assets", folder, f), encoding="utf-8").read()
            name = f[:-4]
            w, h = svg_size(text)
            cx, cy, s = place(name, slot, w, h)
            parts.append(dict(slot=slot, name=name, inner=strip_svg(text), w=w, h=h, cx=cx, cy=cy, s=s))
    # The top of the area: the highest part (open frame), at most the canvas top.
    top = max(0.0, min(p["cy"] - p["h"] * p["s"] / 2 for p in parts))
    left = FRAME_X
    area_w = BOX_PX
    area_h = int(round((FRAME_Y + FRAME_SIZE - top) * SCALE))
    canvas_px = 1000 * SCALE
    for p in parts:
        # Clip like the creator: left, right and bottom at the inside of the frame.
        clip = (f'<clipPath id="c"><rect x="{INNER_X}" y="-2000" width="{INNER_SIZE}" '
                f'height="{INNER_Y + INNER_SIZE + 2000}"/></clipPath>')
        x = p["cx"] - p["w"] * p["s"] / 2
        y = p["cy"] - p["h"] * p["s"] / 2
        svg = (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{left} {top} {FRAME_SIZE} '
               f'{FRAME_Y + FRAME_SIZE - top}">{clip}<g clip-path="url(#c)">'
               f'<svg x="{x}" y="{y}" width="{p["w"] * p["s"]}" height="{p["h"] * p["s"]}" '
               f'viewBox="0 0 {p["w"]} {p["h"]}">{p["inner"]}</svg></g></svg>')
        rows = quantise(render_svg(svg, area_w, area_h))
        b = bbox(rows)
        if not b:
            sys.exit(f"{p['name']}: empty")
        p["rows"], p["box"] = rows, b
    del canvas_px
    return parts, top, area_w, area_h


def logo(pkg, height):
    text = open(os.path.join(pkg, "Assets", "Logos", "40C3_Logo_0.svg"), encoding="utf-8").read()
    w, h = svg_size(text)
    width = int(round(height * w / h))
    img = render_svg(text, width, height)
    px = img.load()
    rows = [[3 if px[x, y][3] >= 128 else 0 for x in range(width)] for y in range(height)]
    return rows


def write_citizen(path, parts, area_w, area_h, top, logo_rows):
    frame_y = int(round((FRAME_Y - top) * SCALE))
    frame_px = max(2, int(round(FRAME_STROKE * SCALE)))
    entries = []
    blobs = bytearray()
    counts = {}
    items = [(SLOTS.index(next(s for s in SLOTS if s[0] == p["slot"])), p) for p in parts]
    items.append((SLOT_LOGO, dict(name="Logo", rows=logo_rows, box=bbox(logo_rows))))
    header_len = 16
    table_len = 32 * len(items)
    for slot, p in items:
        x0, y0, x1, y1 = p["box"]
        data = rle(p["rows"], x0, y0, x1, y1)
        idx = counts.get(slot, 0)
        counts[slot] = idx + 1
        label = p["name"].split("_")[-1].encode()[:11]
        entries.append(struct.pack("<BBhhHHHII12s", slot, idx, x0, y0, x1 - x0, y1 - y0, 0,
                                   header_len + table_len + len(blobs), len(data), label))
        blobs += data
    with open(path, "wb") as f:
        f.write(b"CZN1")
        f.write(struct.pack("<HHHHHH", len(items), area_w, area_h, 0, frame_y, frame_px))
        for e in entries:
            f.write(e)
        f.write(blobs)
    return frame_y, frame_px


# ---- fonts ------------------------------------------------------------------

LATIN1 = "".join(chr(c) for c in range(0x20, 0x7F)) + "".join(chr(c) for c in range(0xA0, 0x100))
GERMAN = "".join(chr(c) for c in range(0x20, 0x7F)) + "ÄÖÜäöüß·…–"

# id, file, size in px, characters. The app names fonts by id.
FONTS = [
    (0, "jersey-10-latin-400-normal.ttf", 150, "HELO"),          # "HELLO"
    (1, "jersey-10-latin-400-normal.ttf", 120, LATIN1),          # the name, largest first
    (2, "jersey-10-latin-400-normal.ttf", 96, LATIN1),
    (3, "jersey-10-latin-400-normal.ttf", 76, LATIN1),
    (4, "jersey-10-latin-400-normal.ttf", 60, LATIN1),
    (5, "jersey-10-latin-400-normal.ttf", 48, LATIN1),
    (6, "Hack-Bold.ttf", 30, GERMAN),                            # "my name is", editor
    (7, "Hack-Regular.ttf", 20, GERMAN),                         # hints
    (8, "jersey-10-latin-400-normal.ttf", 40, LATIN1),           # editor title, buttons
]


def glyphs(font, chars):
    out = []
    for ch in chars:
        if font.getmask(ch).getbbox() is None and ch != " ":
            # Missing glyphs render as nothing; skip them except the space.
            if ch.strip():
                continue
        x0, y0, x1, y1 = font.getbbox(ch, anchor="la")
        adv = int(round(font.getlength(ch)))
        w, h = max(0, x1 - x0), max(0, y1 - y0)
        bits = bytearray()
        if w and h:
            img = Image.new("L", (w, h), 0)
            ImageDraw.Draw(img).text((-x0, -y0), ch, font=font, fill=255, anchor="la")
            px = img.load()
            stride = (w + 7) // 8
            for y in range(h):
                row = bytearray(stride)
                for x in range(w):
                    if px[x, y] >= 128:
                        row[x >> 3] |= 0x80 >> (x & 7)
                bits += row
        out.append((ord(ch), w, h, x0, y0, adv, bytes(bits)))
    return out


def write_fonts(path, pkg):
    fonts = []
    for fid, file, px, chars in FONTS:
        font = ImageFont.truetype(os.path.join(pkg, "fonts", file), px)
        ascent, descent = font.getmetrics()
        fonts.append((fid, px, ascent, descent, glyphs(font, chars)))
    header = 8 + 16 * len(fonts)
    tables = sum(12 * len(f[4]) for f in fonts)
    data_off = header + tables
    head = bytearray(b"FNT1" + struct.pack("<HH", len(fonts), 0))
    table = bytearray()
    data = bytearray()
    for fid, px, ascent, descent, gl in fonts:
        head += struct.pack("<BBBBHHII", fid, px, ascent, descent, len(gl), 0, header + len(table), 0)
        for code, w, h, x0, y0, adv, bits in gl:
            if w > 255 or h > 255 or not -128 <= x0 < 128 or not -128 <= y0 < 128 or adv > 255:
                sys.exit(f"font {fid}: glyph {chr(code)!r} out of range")
            table += struct.pack("<HBBbbBBI", code, w, h, x0, y0, adv, 0, data_off + len(data))
            data += bits
    with open(path, "wb") as f:
        f.write(head + table + data)
    return {f[0]: f for f in fonts}


NOTICE = """Assets of the name badge, made by tools/gen_assets.py from the 40C3 design package
(https://events.ccc.de/congress/2026/infos/styleguide/).

citizen.bin  Citizen creator parts and the 40C3 logo by the 40C3 design team, CC0 1.0
             (https://creativecommons.org/publicdomain/zero/1.0/), rendered in four grey levels.
             Part positions after the unofficial citizen creator by sebastian-tschen (CC0).
fonts.bin    Bitmaps of Jersey 10 (https://github.com/scfried/soft-type-jersey, SIL Open Font
             License 1.1, see LICENSE-Jersey10.txt) and Hack (https://github.com/source-foundry/Hack,
             MIT and Bitstream Vera License, see LICENSE-Hack.txt).
"""


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("package")
    ap.add_argument("--out", default=os.path.join(APP, "assets"))
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    parts, top, area_w, area_h = avatar_parts(args.package)
    logo_rows = logo(args.package, 60)
    write_citizen(os.path.join(args.out, "citizen.bin"), parts, area_w, area_h, top, logo_rows)
    write_fonts(os.path.join(args.out, "fonts.bin"), args.package)
    # The fonts travel with their licences (SIL OFL 1.1, MIT/Bitstream Vera).
    shutil.copyfile(os.path.join(args.package, "fonts", "jersey-10_License.txt"),
                    os.path.join(args.out, "LICENSE-Jersey10.txt"))
    shutil.copyfile(os.path.join(args.package, "fonts", "Hack-License.txt"), os.path.join(args.out, "LICENSE-Hack.txt"))
    with open(os.path.join(args.out, "NOTICE.txt"), "w", encoding="utf-8") as f:
        f.write(NOTICE)
    for name in ("citizen.bin", "fonts.bin"):
        print(f"{name}: {os.path.getsize(os.path.join(args.out, name))} bytes")
    print(f"avatar area {area_w} x {area_h} px, canvas top {top:.0f}")


if __name__ == "__main__":
    main()
