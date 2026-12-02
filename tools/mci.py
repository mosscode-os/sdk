#!/usr/bin/env python3
"""Turns a picture into a Mosscode picture file (.mci) for MC_UI_IMAGE.

    tools/mci.py IN.png OUT.mci [--width W] [--height H] [--no-dither]

Reads PNG (8 bit per channel, grey or colour, with or without alpha, not
interlaced) and PGM (P2/P5, 8 bit), without extra Python packages. Colour
becomes grey, transparent becomes white. With --width and/or --height the
picture is scaled (one alone keeps the aspect ratio). The four levels of the
panel come by error diffusion (Floyd-Steinberg); --no-dither rounds instead,
which suits drawings with few grey areas.

.mci: "MCI2", width and height (16 bit, little endian), then the rows: 2 bits
per pixel (0 black, 1 dark, 2 light, 3 white), the leftmost in the high bits,
every row starting on a new byte. At most 448 x 800 pixels (gate ABI 0.21).
"""
import argparse
import struct
import sys
import zlib

MAX_W, MAX_H = 448, 800


class Error(Exception):
    pass


def read_png(data):
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise Error("not a PNG file")
    pos, idat, w = 8, b"", None
    while pos + 8 <= len(data):
        n, kind = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + n]
        pos += 12 + n
        if kind == b"IHDR":
            w, h, depth, ctype, _, _, interlace = struct.unpack(">IIBBBBB", body)
            if depth != 8 or ctype not in (0, 2, 4, 6) or interlace:
                raise Error("only 8-bit PNG without palette or interlacing")
        elif kind == b"IDAT":
            idat += body
        elif kind == b"IEND":
            break
    if w is None:
        raise Error("PNG without header")
    channels = {0: 1, 2: 3, 4: 2, 6: 4}[ctype]
    raw = zlib.decompress(idat)
    stride = w * channels
    rows, prev = [], bytearray(stride)
    for y in range(h):
        f = raw[y * (stride + 1)]
        line = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            a = line[i - channels] if i >= channels else 0
            b = prev[i]
            c = prev[i - channels] if i >= channels else 0
            if f == 1:
                line[i] = (line[i] + a) & 255
            elif f == 2:
                line[i] = (line[i] + b) & 255
            elif f == 3:
                line[i] = (line[i] + (a + b) // 2) & 255
            elif f == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
            elif f != 0:
                raise Error("bad PNG filter")
        rows.append(line)
        prev = line
    grey = []
    for line in rows:
        out = []
        for x in range(w):
            px = line[x * channels:(x + 1) * channels]
            if channels in (1, 2):
                v = px[0]
            else:
                v = (299 * px[0] + 587 * px[1] + 114 * px[2]) // 1000
            alpha = px[-1] if channels in (2, 4) else 255
            out.append((v * alpha + 255 * (255 - alpha)) / 255.0)
        grey.append(out)
    return w, h, grey


def read_pgm(data):
    tokens, pos = [], 2
    while len(tokens) < 3:
        while data[pos:pos + 1].isspace():
            pos += 1
        if data[pos:pos + 1] == b"#":
            pos = data.index(b"\n", pos)
            continue
        end = pos
        while not data[end:end + 1].isspace():
            end += 1
        tokens.append(int(data[pos:end]))
        pos = end
    w, h, maxval = tokens
    if maxval > 255:
        raise Error("only 8-bit PGM")
    if data[:2] == b"P5":
        px = data[pos + 1:pos + 1 + w * h]
    else:
        px = [int(t) for t in data[pos:].split()][:w * h]
    if len(px) < w * h:
        raise Error("PGM too short")
    return w, h, [[px[y * w + x] * 255.0 / maxval for x in range(w)] for y in range(h)]


def scale(w, h, grey, nw, nh):
    """Box filter: every new pixel is the mean of the old ones it covers."""
    out = []
    for y in range(nh):
        y0, y1 = y * h // nh, max(y * h // nh + 1, (y + 1) * h // nh)
        row = []
        for x in range(nw):
            x0, x1 = x * w // nw, max(x * w // nw + 1, (x + 1) * w // nw)
            total = sum(grey[yy][xx] for yy in range(y0, y1) for xx in range(x0, x1))
            row.append(total / ((y1 - y0) * (x1 - x0)))
        out.append(row)
    return out


def quantize(w, h, grey, dither):
    levels = []
    err = [row[:] for row in grey]
    for y in range(h):
        row = []
        for x in range(w):
            v = min(255.0, max(0.0, err[y][x]))
            q = min(3, max(0, int(v / 85.0 + 0.5)))
            row.append(q)
            if dither:
                e = v - q * 85.0
                if x + 1 < w:
                    err[y][x + 1] += e * 7 / 16
                if y + 1 < h:
                    if x > 0:
                        err[y + 1][x - 1] += e * 3 / 16
                    err[y + 1][x] += e * 5 / 16
                    if x + 1 < w:
                        err[y + 1][x + 1] += e * 1 / 16
        levels.append(row)
    return levels


def encode(w, h, levels):
    out = bytearray(b"MCI2" + struct.pack("<HH", w, h))
    for row in levels:
        for x in range(0, w, 4):
            b = 0
            for k in range(4):
                b |= (row[x + k] if x + k < w else 3) << (6 - 2 * k)
            out.append(b)
    return bytes(out)


def main(argv):
    ap = argparse.ArgumentParser(description="PNG or PGM to a Mosscode picture (.mci)")
    ap.add_argument("input")
    ap.add_argument("output")
    ap.add_argument("--width", type=int)
    ap.add_argument("--height", type=int)
    ap.add_argument("--no-dither", action="store_true")
    a = ap.parse_args(argv)
    try:
        data = open(a.input, "rb").read()
        if data[:2] in (b"P2", b"P5"):
            w, h, grey = read_pgm(data)
        else:
            w, h, grey = read_png(data)
        nw, nh = a.width, a.height
        if nw and not nh:
            nh = max(1, round(h * nw / w))
        elif nh and not nw:
            nw = max(1, round(w * nh / h))
        if nw and nh:
            grey, w, h = scale(w, h, grey, nw, nh), nw, nh
        if not (0 < w <= MAX_W and 0 < h <= MAX_H):
            raise Error(f"{w} x {h} pixels: at most {MAX_W} x {MAX_H} (use --width/--height)")
        open(a.output, "wb").write(encode(w, h, quantize(w, h, grey, not a.no_dither)))
    except (Error, OSError, zlib.error, ValueError) as e:
        print(f"mci.py: {e}", file=sys.stderr)
        return 1
    print(f"{a.output}: {w} x {h}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
