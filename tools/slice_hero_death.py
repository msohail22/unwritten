from collections import deque
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
RAW_DEATH = ROOT / "assets/art/raw/floor01/60_nameless_death_raw.jpg"
RAW_PIT = ROOT / "assets/art/raw/floor01/61_nameless_pitfall_raw.jpg"
OUT_DEATH = ROOT / "assets/art/common/hero/hero_death.png"
OUT_PIT = ROOT / "assets/art/common/hero/hero_pit_fall.png"

DEATH_CELL_W = 144
DEATH_CELL_H = 144
DEATH_FOOT_X = 72
DEATH_FOOT_Y = 128

PIT_CELL_W = 96
PIT_CELL_H = 112
PIT_FOOT_X = 48
PIT_FOOT_Y = 96


def is_magenta_bg(r: int, g: int, b: int) -> bool:
    return min(r, b) - g >= 70 and r >= 130 and b >= 130


def chroma_key_magenta(img: Image.Image) -> Image.Image:
    rgba = img.convert("RGBA")
    w, h = rgba.size
    px = rgba.load()

    for y in range(h):
        for x in range(w):
            r, g, b, _ = px[x, y]
            if is_magenta_bg(r, g, b):
                px[x, y] = (0, 0, 0, 0)

    for _ in range(2):
        edits: list[tuple[int, int, tuple[int, int, int, int]]] = []
        for y in range(h):
            for x in range(w):
                r, g, b, a = px[x, y]
                if a == 0:
                    continue
                if any(
                    0 <= nx < w and 0 <= ny < h and px[nx, ny][3] == 0
                    for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1))
                ):
                    spill = min(r, b) - g
                    if spill > 24:
                        edits.append((x, y, (0, 0, 0, 0)))
                    elif spill > 6:
                        nr = min(r, g + 4)
                        nb = min(b, g + 4)
                        edits.append((x, y, (nr, g, nb, a)))
        for x, y, col in edits:
            px[x, y] = col

    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a == 0:
                continue
            spill = min(r, b) - g
            if spill > 14:
                nr = min(r, g + 6)
                nb = min(b, g + 6)
                px[x, y] = (nr, g, nb, a)

    return rgba


def extract_components(rgba: Image.Image, min_pixels: int = 800) -> list[tuple[int, int, int, int, Image.Image]]:
    w, h = rgba.size
    px = rgba.load()
    visited = [[False] * w for _ in range(h)]
    comps: list[tuple[int, int, int, int, Image.Image]] = []

    for y in range(h):
        for x in range(w):
            if visited[y][x] or px[x, y][3] == 0:
                continue
            q: deque[tuple[int, int]] = deque([(x, y)])
            visited[y][x] = True
            pts: list[tuple[int, int]] = []
            x0 = x1 = x
            y0 = y1 = y
            while q:
                cx, cy = q.popleft()
                pts.append((cx, cy))
                if cx < x0:
                    x0 = cx
                if cx > x1:
                    x1 = cx
                if cy < y0:
                    y0 = cy
                if cy > y1:
                    y1 = cy
                for dy in (-1, 0, 1):
                    for dx in (-1, 0, 1):
                        if dx == 0 and dy == 0:
                            continue
                        nx, ny = cx + dx, cy + dy
                        if 0 <= nx < w and 0 <= ny < h and not visited[ny][nx] and px[nx, ny][3] > 0:
                            visited[ny][nx] = True
                            q.append((nx, ny))
            if len(pts) < min_pixels:
                continue
            crop = Image.new("RGBA", (x1 - x0 + 1, y1 - y0 + 1), (0, 0, 0, 0))
            cpx = crop.load()
            for cx, cy in pts:
                cpx[cx - x0, cy - y0] = px[cx, cy]
            comps.append((x0, y0, x1 + 1, y1 + 1, crop))
    return comps


def slice_death() -> None:
    im = Image.open(RAW_DEATH).convert("RGB")
    keyed = chroma_key_magenta(im)
    comps = extract_components(keyed, min_pixels=2000)
    assert len(comps) == 8, f"Expected 8 death components, got {len(comps)}"

    row0 = sorted([c for c in comps if c[1] < im.height // 2], key=lambda c: c[0])
    row1 = sorted([c for c in comps if c[1] >= im.height // 2], key=lambda c: c[0])
    assert len(row0) == 4 and len(row1) == 4
    frames = row0 + row1

    stand_h = max(row0[0][3] - row0[0][1], row0[1][3] - row0[1][1])
    scale = 96.0 / float(stand_h)
    sheet = Image.new("RGBA", (DEATH_CELL_W * 8, DEATH_CELL_H), (0, 0, 0, 0))

    for idx, (x0, y0, x1, y1, crop) in enumerate(frames):
        nw = max(1, int(round(crop.width * scale)))
        nh = max(1, int(round(crop.height * scale)))
        resized = crop.resize((nw, nh), Image.Resampling.LANCZOS)
        rpx = resized.load()
        for yy in range(nh):
            for xx in range(nw):
                r, g, b, a = rpx[xx, yy]
                if a < 96:
                    rpx[xx, yy] = (0, 0, 0, 0)
                else:
                    rpx[xx, yy] = (r, g, b, 255)

        if idx < 5:
            lower_xs = [
                xx
                for yy in range(int(nh * 0.55), nh)
                for xx in range(nw)
                if rpx[xx, yy][3] > 128
            ]
            anchor_cx = (min(lower_xs) + max(lower_xs)) * 0.5 if lower_xs else nw * 0.5
        else:
            anchor_cx = nw * 0.5

        dx = max(0, min(DEATH_CELL_W - nw, int(round(DEATH_FOOT_X - anchor_cx))))
        dy = max(0, min(DEATH_CELL_H - nh, DEATH_FOOT_Y - nh))
        sheet.alpha_composite(resized, (idx * DEATH_CELL_W + dx, dy))
        print(f"death frame {idx}: scaled=({nw}x{nh}) pos=({dx},{dy})")

    sheet.save(OUT_DEATH)
    print("Saved:", OUT_DEATH, sheet.size)


def slice_pit() -> None:
    im = Image.open(RAW_PIT).convert("RGB")
    keyed = chroma_key_magenta(im)
    comps = sorted(extract_components(keyed, min_pixels=2000), key=lambda c: c[0])
    assert len(comps) == 4, f"Expected 4 pit components, got {len(comps)}"

    stand_h = comps[0][3] - comps[0][1]
    scale = 96.0 / float(stand_h)
    sheet = Image.new("RGBA", (PIT_CELL_W * 4, PIT_CELL_H), (0, 0, 0, 0))

    for idx, (x0, y0, x1, y1, crop) in enumerate(comps):
        nw = max(1, int(round(crop.width * scale)))
        nh = max(1, int(round(crop.height * scale)))
        if nw > PIT_CELL_W - 2:
            shrink = (PIT_CELL_W - 2) / float(nw)
            nw = max(1, int(round(nw * shrink)))
            nh = max(1, int(round(nh * shrink)))
        resized = crop.resize((nw, nh), Image.Resampling.LANCZOS)
        rpx = resized.load()
        for yy in range(nh):
            for xx in range(nw):
                r, g, b, a = rpx[xx, yy]
                if a < 96:
                    rpx[xx, yy] = (0, 0, 0, 0)
                else:
                    rpx[xx, yy] = (r, g, b, 255)

        dx = max(0, min(PIT_CELL_W - nw, int(round(PIT_FOOT_X - nw * 0.5))))
        if idx < 2:
            dy = max(0, min(PIT_CELL_H - nh, PIT_FOOT_Y - nh))
        else:
            dy = max(0, min(PIT_CELL_H - nh, int(round((PIT_CELL_H - nh) * 0.5))))
        sheet.alpha_composite(resized, (idx * PIT_CELL_W + dx, dy))
        print(f"pit frame {idx}: scaled=({nw}x{nh}) pos=({dx},{dy})")

    sheet.save(OUT_PIT)
    print("Saved:", OUT_PIT, sheet.size)


def main() -> None:
    slice_death()
    slice_pit()


if __name__ == "__main__":
    main()
