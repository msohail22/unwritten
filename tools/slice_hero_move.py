from collections import deque
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
RAW = ROOT / "assets/art/floor01/raw"
OUT_WALK = ROOT / "assets/art/floor01/33_nameless_walk_sheet.png"
OUT_RUN = ROOT / "assets/art/floor01/33_nameless_run_sheet.png"


def key_white_bg(img: Image.Image, thresh: int = 236) -> Image.Image:
    rgba = img.convert("RGBA")
    w, h = rgba.size
    px = rgba.load()
    visited = [[False] * w for _ in range(h)]
    q: deque[tuple[int, int]] = deque()

    def is_white(x: int, y: int, cutoff: int = thresh) -> bool:
        r, g, b, _ = px[x, y]
        return r >= cutoff and g >= cutoff and b >= cutoff and (max(r, g, b) - min(r, g, b) <= 18)

    for y in range(h):
        for x in range(w):
            if x in (0, w - 1) or y in (0, h - 1):
                if not visited[y][x] and is_white(x, y, thresh):
                    visited[y][x] = True
                    q.append((x, y))
            elif is_white(x, y, 244):
                visited[y][x] = True
                q.append((x, y))

    while q:
        x, y = q.popleft()
        px[x, y] = (0, 0, 0, 0)
        for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
            if 0 <= nx < w and 0 <= ny < h and not visited[ny][nx] and is_white(nx, ny, thresh):
                visited[ny][nx] = True
                q.append((nx, ny))

    for _ in range(2):
        edits: list[tuple[int, int]] = []
        for y in range(1, h - 1):
            for x in range(1, w - 1):
                r, g, b, a = px[x, y]
                if a == 0:
                    continue
                if min(r, g, b) > 165 and (max(r, g, b) - min(r, g, b)) < 26:
                    if any(
                        px[nx, ny][3] == 0
                        for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1))
                    ):
                        edits.append((x, y))
        for x, y in edits:
            px[x, y] = (0, 0, 0, 0)

    soft: list[tuple[int, int, tuple[int, int, int, int]]] = []
    for y in range(1, h - 1):
        for x in range(1, w - 1):
            r, g, b, a = px[x, y]
            if a == 0:
                continue
            if min(r, g, b) > 130 and (max(r, g, b) - min(r, g, b)) < 22:
                if any(
                    px[nx, ny][3] == 0
                    for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1))
                ):
                    soft.append((x, y, (r // 2, g // 2, b // 2, 160)))
    for x, y, col in soft:
        px[x, y] = col
    return rgba


def find_runs(flags: list[bool], min_len: int = 12) -> list[tuple[int, int]]:
    runs: list[tuple[int, int]] = []
    start = None
    for idx, active in enumerate(flags):
        if active and start is None:
            start = idx
        elif not active and start is not None:
            if idx - start >= min_len:
                runs.append((start, idx))
            start = None
    if start is not None and len(flags) - start >= min_len:
        runs.append((start, len(flags)))
    return runs


def extract_grid(path: Path, expected_rows: int, expected_cols: int) -> list[list[Image.Image]]:
    im = Image.open(path).convert("RGB")
    w, h = im.size
    px = im.load()
    y_flags = [any(min(px[x, y]) < 220 for x in range(w)) for y in range(h)]
    y_runs = find_runs(y_flags)
    assert len(y_runs) == expected_rows, f"{path.name}: expected {expected_rows} rows, got {len(y_runs)}"
    grid: list[list[Image.Image]] = []
    for y0, y1 in y_runs:
        x_flags = [any(min(px[x, y]) < 220 for y in range(y0, y1)) for x in range(w)]
        x_runs = find_runs(x_flags)
        assert len(x_runs) == expected_cols, f"{path.name}: expected {expected_cols} cols, got {len(x_runs)}"
        row: list[Image.Image] = []
        for x0, x1 in x_runs:
            pad = 8
            crop = im.crop((max(0, x0 - pad), max(0, y0 - pad), min(w, x1 + pad), min(h, y1 + pad)))
            keyed = key_white_bg(crop)
            bbox = keyed.getbbox()
            assert bbox is not None
            row.append(keyed.crop(bbox))
        grid.append(row)
    return grid


def pack_sheet(
    rows: list[list[Image.Image]], cell_w: int, cell_h: int, target_max_h: list[int]
) -> Image.Image:
    n_frames = len(rows[0])
    sheet = Image.new("RGBA", (cell_w * 4 * n_frames, cell_h), (0, 0, 0, 0))
    for r_idx, row in enumerate(rows):
        max_raw_h = max(im.height for im in row)
        scale = target_max_h[r_idx] / max_raw_h
        max_w = max(im.width * scale for im in row)
        if max_w > cell_w - 2:
            scale *= (cell_w - 2) / max_w
        for c_idx, im in enumerate(row):
            nw = max(1, int(round(im.width * scale)))
            nh = max(1, int(round(im.height * scale)))
            resized = im.resize((nw, nh), Image.Resampling.LANCZOS)
            rpx = resized.load()
            hood_xs = [
                x
                for y in range(max(1, int(nh * 0.30)))
                for x in range(nw)
                if rpx[x, y][3] > 80
            ]
            hood_cx = (min(hood_xs) + max(hood_xs)) * 0.5 if hood_xs else nw * 0.5
            dx = max(0, min(cell_w - nw, int(round(cell_w * 0.5 - hood_cx))))
            dy = cell_h - nh
            sheet.alpha_composite(resized, ((r_idx * n_frames + c_idx) * cell_w + dx, dy))
    return sheet


def main() -> None:
    walk_all = extract_grid(RAW / "58_nameless_walk_raw.jpg", 3, 6)
    walk_east = extract_grid(RAW / "58_nameless_walk_east_raw.jpg", 1, 6)[0]
    walk_s = [walk_all[0][1], walk_all[0][2], walk_all[0][4], walk_all[0][5]]
    walk_e = [walk_east[0], walk_east[2], walk_east[1], walk_east[5]]
    walk_n = [walk_all[2][1], walk_all[2][2], walk_all[2][4], walk_all[2][5]]
    walk_w = [im.transpose(Image.Transpose.FLIP_LEFT_RIGHT) for im in walk_e]
    walk_sheet = pack_sheet([walk_s, walk_e, walk_n, walk_w], 80, 96, [96, 95, 94, 95])
    walk_sheet.save(OUT_WALK)

    run_v3 = extract_grid(RAW / "59_nameless_run_raw_v3.jpg", 3, 6)
    run_v1 = extract_grid(RAW / "59_nameless_run_raw_v1.jpg", 3, 6)
    run_v3[0][4] = run_v3[0][1].transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    run_v3[1][4] = run_v1[1][1]
    run_rows = [
        run_v3[0],
        run_v3[1],
        run_v3[2],
        [im.transpose(Image.Transpose.FLIP_LEFT_RIGHT) for im in run_v3[1]],
    ]
    run_sheet = pack_sheet(run_rows, 96, 96, [95, 94, 94, 94])
    run_sheet.save(OUT_RUN)

    print("Saved:", OUT_WALK, walk_sheet.size)
    print("Saved:", OUT_RUN, run_sheet.size)


if __name__ == "__main__":
    main()
