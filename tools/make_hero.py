import struct, zlib, pathlib

PAL = {
    ".": (0, 0, 0, 0),
    "K": (8, 20, 30, 255),
    "C": (32, 57, 79, 255),
    "c": (45, 76, 102, 255),
    "S": (129, 98, 113, 255),
    "F": (195, 163, 138, 255),
    "W": (246, 214, 189, 255),
    "B": (78, 73, 95, 255),
}

DOWN = """
................
................
.....KKKKKK.....
....KKccccKK....
...KKcccccccK...
...KcccKKKcccK..
...KccKSSSKccK..
...KccKSFFSKccK.
...KcccKSSKcccK.
...KCccccccccCK.
..KCCccccccccCCK
..KCCcccWWcccCCK
..KCCcccWWcccCCK
..KCCccccccccCCK
..KCCccccccccCCK
..KCCCcccccCCCK.
...KCCCcccCCCK..
...KCCCCCCCCCK..
....KCCCCCCCK...
....KCCCCCCCK...
.....KBBKBBK....
.....KBBKBBK....
.....KBBKBBK....
......KK.KK.....
"""

UP = """
................
................
.....KKKKKK.....
....KKccccKK....
...KKcccccccK...
...KcccccccccK..
...KcccccccccK..
...KcccccccccK.
...KcccccccccK.
...KCccccccccCK.
..KCCccccccccCCK
..KCCccccccccCCK
..KCCccWWWWccCCK
..KCCccccccccCCK
..KCCccccccccCCK
..KCCCcccccCCCK.
...KCCCcccCCCK..
...KCCCCCCCCCK..
....KCCCCCCCK...
....KCCCCCCCK...
.....KBBKBBK....
.....KBBKBBK....
.....KBBKBBK....
......KK.KK.....
"""

SIDE = """
................
................
.....KKKKK......
....KKcccKK.....
...KKccccccK....
...KcccKSSSK....
...KccKSFFSK....
...KccKSSFFK....
...KcccKSSSK....
...KCcccccCK....
..KCCcccccCCK...
..KCCccWWcCCK...
..KCCccWWcCCK...
..KCCcccccCCK...
..KCCcccccCCK...
..KCCCcccCCCK...
...KCCCcCCCK....
...KCCCCCCCK....
....KCCCCCK.....
....KCCCCCK.....
.....KBBBK......
.....KBBBK......
.....KBBBK......
......KKK.......
"""


def grid(text):
    rows = [r for r in text.strip("\n").split("\n")]
    assert len(rows) == 24, len(rows)
    rows = [r.ljust(16, ".")[:16] for r in rows]
    return [list(r) for r in rows]


def legs(g, phase):
    out = [row[:] for row in g]
    if phase == 0:
        return out
    for y in range(20, 24):
        row = out[y]
        shift = 1 if phase == 1 else -1
        new = ["."] * 16
        for x in range(16):
            if row[x] in ("B", "K") and y >= 20:
                nx = x + shift
                if 0 <= nx < 16:
                    new[nx] = row[x]
            elif row[x] != ".":
                new[x] = row[x]
        out[y] = new
    return out


def bob(g, up1):
    if not up1:
        return g
    out = [["."] * 16 for _ in range(24)]
    for y in range(2, 20):
        out[y - 1] = g[y][:]
    for y in range(19, 24):
        out[y] = g[y][:]
    return out


def frames(base):
    g = grid(base)
    return [legs(g, 0), bob(legs(g, 1), True), legs(g, 0), bob(legs(g, 2), True)]


def png(path, w, h, px):
    raw = b"".join(b"\x00" + bytes(v for x in range(w) for v in px[y][x]) for y in range(h))

    def chunk(tag, data):
        c = tag + data
        return struct.pack(">I", len(data)) + c + struct.pack(">I", zlib.crc32(c))

    out = b"\x89PNG\r\n\x1a\n"
    out += chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
    out += chunk(b"IDAT", zlib.compress(raw, 9))
    out += chunk(b"IEND", b"")
    pathlib.Path(path).write_bytes(out)


rows = [frames(DOWN), frames(UP), frames(SIDE)]
W, H = 16 * 4, 24 * 3
px = [[(0, 0, 0, 0)] * W for _ in range(H)]
px = [list(r) for r in px]
for ry, row in enumerate(rows):
    for fx, f in enumerate(row):
        for y in range(24):
            for x in range(16):
                px[ry * 24 + y][fx * 16 + x] = PAL[f[y][x]]

png("assets/art/unused/old_pixel_hero_nameless.png", W, H, px)
print("wrote assets/art/unused/old_pixel_hero_nameless.png", W, "x", H)
