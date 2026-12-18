#!/usr/bin/env python3
# Makes the two small color fonts tests/std_gfx_font_color uses (their
# own work: no license but this repo's):
#   color-test.ttf: outlines (glyf) and both color kinds:
#     'A' (U+41): a square, plain;
#     U+2764 (a heart): COLR layers: a big square in red, a small one in
#       white over it; its plain glyph a square;
#     U+1F600 (a face): a CBDT picture, 20 x 20 at 20 ppem: its top half
#       yellow, its bottom half blue.
#   color-bitmap-test.ttf: the face's picture only (no outlines: CBDT fonts
#     such as Noto Color Emoji).
# Run from anywhere: python3 tests/fonts/make_color_test.py
import os, struct, zlib

here = os.path.dirname(os.path.abspath(__file__))
UPEM = 1000


def png(w, h, pixel):
    raw = b''.join(b'\0' + b''.join(bytes(pixel(x, y)) for x in range(w)) for y in range(h))
    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xffffffff)
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)) +
            chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))


def square(x0, y0, x1, y1):
    # a simple glyph: one contour, four on-curve points
    pts = [(x0, y0), (x0, y1), (x1, y1), (x1, y0)]
    out = struct.pack('>hhhhh', 1, x0, y0, x1, y1) + struct.pack('>H', 3) + struct.pack('>H', 0)
    out += bytes([1] * 4)                        # (flags: on curve, 16-bit deltas)
    last = 0
    for x, _ in pts:
        out += struct.pack('>h', x - last)
        last = x
    last = 0
    for _, y in pts:
        out += struct.pack('>h', y - last)
        last = y
    return out + (b'\0' if len(out) % 2 else b'')


def font(path, outlines):
    # glyphs: 0 .notdef, 1 'A', 2 the heart, 3 its big layer, 4 its small one, 5 the face
    n = 6
    cmap_map = [(0x41, 1), (0x2764, 2), (0x1F600, 5)]
    t = {}
    t['head'] = struct.pack('>IIIIHHqqhhhhHHhhh', 0x00010000, 0x00010000, 0, 0x5F0F3CF5, 0, UPEM, 0, 0,
                            0, -200, 1000, 800, 0, 8, 2, 1, 0)
    t['hhea'] = struct.pack('>IhhhHhhhhhhhhhhhH', 0x00010000, 800, -200, 0, 1000, 0, 0, 1000, 1, 0, 0,
                            0, 0, 0, 0, 0, n)
    t['maxp'] = struct.pack('>IH', 0x00005000, n)
    t['hmtx'] = b''.join(struct.pack('>Hh', 1000, 0) for _ in range(n))
    groups = b''.join(struct.pack('>III', cp, cp, g) for cp, g in cmap_map)
    sub = struct.pack('>HHIII', 12, 0, 16 + len(groups), 0, len(cmap_map)) + groups
    t['cmap'] = struct.pack('>HHHHI', 0, 1, 3, 10, 12) + sub
    if outlines:
        glyphs = [b'', square(100, 0, 900, 700), square(100, 0, 900, 700), square(0, -100, 1000, 800),
                  square(300, 200, 700, 500), b'']
        glyf, loca = b'', []
        for g in glyphs:
            loca.append(len(glyf))
            glyf += g
        loca.append(len(glyf))
        t['glyf'] = glyf
        t['loca'] = b''.join(struct.pack('>I', o) for o in loca)
        # COLR v0: glyph 2's layers: 3 in palette 0 (red), 4 in palette 1 (white)
        t['COLR'] = (struct.pack('>HHIIH', 0, 1, 14, 20, 2) + struct.pack('>HHH', 2, 0, 2) +
                     struct.pack('>HH', 3, 0) + struct.pack('>HH', 4, 1))
        t['CPAL'] = struct.pack('>HHHHIH', 0, 2, 1, 2, 14, 0) + bytes([0, 0, 255, 255, 255, 255, 255, 255])
    # CBDT: glyph 5's picture, 20 x 20 at 20 ppem
    pic = png(20, 20, lambda x, y: (255, 220, 0, 255) if y < 10 else (0, 80, 255, 255))
    glyph = struct.pack('>BBbbB', 20, 20, 0, 16, 20) + struct.pack('>I', len(pic)) + pic
    t['CBDT'] = struct.pack('>I', 0x00030000) + glyph
    array = 8 + 48                               # (the index subtable array, after the one size)
    subtable = struct.pack('>HHI', 1, 17, 4) + struct.pack('>II', 0, len(glyph))
    line = struct.pack('>bbBbbbbbbbbb', 16, -4, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0)
    size = (struct.pack('>IIII', array, 8 + len(subtable), 1, 0) + line + line +
            struct.pack('>HHBBBb', 5, 5, 20, 20, 32, 1))
    t['CBLC'] = struct.pack('>II', 0x00030000, 1) + size + struct.pack('>HHI', 5, 5, 8) + subtable

    tags = sorted(t)
    out = struct.pack('>IHHHH', 0x00010000, len(tags), 0, 0, 0)
    off = 12 + 16 * len(tags)
    body = b''
    for tag in tags:
        data = t[tag]
        out += struct.pack('>4sIII', tag.encode(), 0, off + len(body), len(data))
        body += data + b'\0' * (-len(data) % 4)
    open(path, 'wb').write(out + body)


font(os.path.join(here, 'color-test.ttf'), True)
font(os.path.join(here, 'color-bitmap-test.ttf'), False)
