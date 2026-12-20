from collections import deque
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "assets/art/floor01/raw/56_run_and_arch_sheet.jpg"
OUT_RUN = ROOT / "assets/art/floor01/33_nameless_run_sheet.png"
OUT_ARCH = ROOT / "assets/art/floor01/56_passage_arch.png"
OUT_EDGES = ROOT / "assets/art/floor01/57_interior_wall_edges.png"
PREVIEW = Path(
    "/home/msohail22/.gemini/antigravity-cli/brain/"
    "c019bd6a-119e-49f3-a013-f07b77bf9bdb/scratch/run_and_arch_preview.png"
)


def flood_key_black(img: Image.Image, thresh: int = 18) -> Image.Image:
    rgba = img.convert("RGBA")
    w, h = rgba.size
    px = rgba.load()
    visited = [[False] * w for _ in range(h)]
    q: deque[tuple[int, int]] = deque()

    def is_bg(x: int, y: int) -> bool:
        r, g, b, _ = px[x, y]
        return r <= thresh and g <= thresh and b <= thresh

    for x in range(w):
        for y in (0, h - 1):
            if not visited[y][x] and is_bg(x, y):
                visited[y][x] = True
                q.append((x, y))
    for y in range(h):
        for x in (0, w - 1):
            if not visited[y][x] and is_bg(x, y):
                visited[y][x] = True
                q.append((x, y))

    while q:
        x, y = q.popleft()
        px[x, y] = (0, 0, 0, 0)
        for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
            if 0 <= nx < w and 0 <= ny < h and not visited[ny][nx] and is_bg(nx, ny):
                visited[ny][nx] = True
                q.append((nx, ny))

    # Feather 1px dark JPEG halo directly touching transparent exterior
    halo: list[tuple[int, int, int]] = []
    for y in range(1, h - 1):
        for x in range(1, w - 1):
            r, g, b, a = px[x, y]
            if a == 0:
                continue
            lum = max(r, g, b)
            if lum < 30:
                if any(
                    px[nx, ny][3] == 0
                    for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1))
                ):
                    halo.append((x, y, max(0, int((lum - 14) * 16))))
    for x, y, na in halo:
        r, g, b, _ = px[x, y]
        px[x, y] = (r, g, b, min(255, na))
    return rgba


def find_runs(flags: list[bool], min_len: int = 8) -> list[tuple[int, int]]:
    runs: list[tuple[int, int]] = []
    start = None
    for i, v in enumerate(flags):
        if v and start is None:
            start = i
        elif not v and start is not None:
            if i - start >= min_len:
                runs.append((start, i))
            start = None
    if start is not None and len(flags) - start >= min_len:
        runs.append((start, len(flags)))
    return runs


def slice_run_sheet(raw: Image.Image) -> Image.Image:
    w, h = raw.size
    px = raw.load()
    left_w = 720
    y_flags = [any(max(px[x, y][:3]) > 22 for x in range(left_w)) for y in range(h)]
    y_runs = find_runs(y_flags)
    assert len(y_runs) == 4, f"Expected 4 run rows, got {y_runs}"

    cell_w, cell_h = 96, 96
    sheet = Image.new("RGBA", (cell_w * 16, cell_h), (0, 0, 0, 0))
    target_heights = [90, 86, 91, 86]

    for r_idx, (y0, y1) in enumerate(y_runs):
        x_flags = [any(max(px[x, y][:3]) > 22 for y in range(y0, y1)) for x in range(left_w)]
        x_runs = find_runs(x_flags)
        assert len(x_runs) == 4, f"Row {r_idx}: expected 4 frames, got {x_runs}"
        th = target_heights[r_idx]

        for c_idx, (x0, x1) in enumerate(x_runs):
            pad = 6
            crop = raw.crop(
                (max(0, x0 - pad), max(0, y0 - pad), min(left_w, x1 + pad), min(h, y1 + pad))
            )
            keyed = flood_key_black(crop, thresh=20)
            bbox = keyed.getbbox()
            assert bbox is not None
            trimmed = keyed.crop(bbox)
            tw, th_src = trimmed.size
            scale = th / th_src
            nw = max(1, int(round(tw * scale)))
            nh = max(1, int(round(th_src * scale)))
            if nw > cell_w - 2:
                scale = (cell_w - 2) / tw
                nw = cell_w - 2
                nh = max(1, int(round(th_src * scale)))
            resized = trimmed.resize((nw, nh), Image.Resampling.LANCZOS)

            # Anchor horizontally by hood center (top 32% of sprite) so billowing cape trails naturally
            rpx = resized.load()
            hood_xs = [
                x
                for y in range(max(1, int(nh * 0.32)))
                for x in range(nw)
                if rpx[x, y][3] > 60
            ]
            hood_cx = (min(hood_xs) + max(hood_xs)) * 0.5 if hood_xs else nw * 0.5
            dx = int(round(cell_w * 0.5 - hood_cx))
            dx = max(0, min(cell_w - nw, dx))
            dy = cell_h - nh
            sheet.alpha_composite(resized, (r_idx * 4 * cell_w + c_idx * cell_w + dx, dy))

    return sheet


def slice_arch(raw: Image.Image) -> Image.Image:
    crop = raw.crop((770, 30, 1246, 364))
    rgba = flood_key_black(crop, thresh=14)
    bbox = rgba.getbbox()
    assert bbox is not None
    trimmed = rgba.crop(bbox)

    # Restore deep recessed dark shadow inside the stone archway vault so it reads as a solid
    # shadowed architectural portal rather than a transparent hole showing flat floor underneath.
    tw, th = trimmed.size
    tpx = trimmed.load()
    # Archway opening sits between inner pier faces (~20%..80% width, ~36%..100% height).
    # Any transparent pixel below a stone pixel inside the central arch span gets dark vault fill.
    for x in range(int(tw * 0.16), int(tw * 0.84)):
        seen_stone = False
        for y in range(th):
            if tpx[x, y][3] > 180:
                seen_stone = True
            elif seen_stone and tpx[x, y][3] < 200:
                # Subtle vertical gradient: pitch-dark under keystone, slightly softer near floor
                t = y / max(1, th - 1)
                a = int(round(248 - 36 * max(0.0, (t - 0.65) / 0.35)))
                tpx[x, y] = (10, 13, 19, a)

    return trimmed.resize((128, 90), Image.Resampling.LANCZOS)


def slice_wall_edges(raw: Image.Image) -> Image.Image:
    # Use the clean left piece (no watermark!) at x=774..902, y=409..545 (top-down stone coping cap)
    cap_crop = raw.crop((774, 409, 903, 545))
    cap_rgba = flood_key_black(cap_crop, thresh=14)
    bbox = cap_rgba.getbbox()
    assert bbox is not None
    cap = cap_rgba.crop(bbox)
    cw, ch = cap.size

    # Measure exact coping border thickness on top and right edges of cap:
    # cap has top horizontal rim (y=0..30), right vertical rim (x=cw-30..cw), and mitered top-right corner!
    rim_px = 14
    tile_w, tile_h = 64, 54

    # Extract clean vertical right rim strip from middle section (y=32..ch-32, x=cw-30..cw)
    v_strip_raw = cap.crop((cw - 30, 34, cw, ch - 34))
    v_right = v_strip_raw.resize((rim_px, tile_h), Image.Resampling.LANCZOS)
    v_left = v_right.transpose(Image.Transpose.FLIP_LEFT_RIGHT)

    # Extract clean horizontal top rim strip from left-middle section (x=0..cw-34, y=0..30)
    h_strip_raw = cap.crop((0, 0, cw - 34, 30))
    h_top = h_strip_raw.resize((tile_w, rim_px), Image.Resampling.LANCZOS)

    # Extract clean mitered top-right corner (x=cw-30..cw, y=0..30)
    corner_tr_raw = cap.crop((cw - 30, 0, cw, 30))
    corner_tr = corner_tr_raw.resize((rim_px, rim_px), Image.Resampling.LANCZOS)
    corner_tl = corner_tr.transpose(Image.Transpose.FLIP_LEFT_RIGHT)

    # Pack 5 cells of 64x54:
    # 0 = Left vertical rim, 1 = Right vertical rim, 2 = Top horizontal rim,
    # 3 = Top-Left mitered corner, 4 = Top-Right mitered corner
    edges = Image.new("RGBA", (tile_w * 5, tile_h), (0, 0, 0, 0))
    edges.alpha_composite(v_left, (0, 0))
    edges.alpha_composite(v_right, (tile_w + tile_w - rim_px, 0))
    edges.alpha_composite(h_top, (tile_w * 2, 0))
    edges.alpha_composite(corner_tl, (tile_w * 3, 0))
    edges.alpha_composite(corner_tr, (tile_w * 4 + tile_w - rim_px, 0))
    return edges


def main() -> None:
    raw = Image.open(SRC).convert("RGBA")
    run_sheet = slice_run_sheet(raw)
    arch = slice_arch(raw)
    edges = slice_wall_edges(raw)

    run_sheet.save(OUT_RUN)
    arch.save(OUT_ARCH)
    edges.save(OUT_EDGES)
    print("Saved:", OUT_RUN, run_sheet.size)
    print("Saved:", OUT_ARCH, arch.size)
    print("Saved:", OUT_EDGES, edges.size)

    # Build a crisp preview image on dark slate checkerboard so we can inspect alpha & alignment
    prev = Image.new("RGBA", (960, 480), (42, 48, 58, 255))
    # Draw 4x4 grid of the 16 run frames on the left (384x384)
    for r in range(4):
        for c in range(4):
            cell = run_sheet.crop(((r * 4 + c) * 96, 0, (r * 4 + c + 1) * 96, 96))
            prev.alpha_composite(cell, (20 + c * 100, 20 + r * 105))
    # Draw arch + composite dividing wall mockup on the right
    prev.alpha_composite(arch.resize((256, 180), Image.Resampling.NEAREST), (470, 30))
    # Show all 5 wall edge cells side-by-side at 2x
    for i in range(5):
        cell = edges.crop((i * 64, 0, (i + 1) * 64, 54)).resize(
            (84, 72), Image.Resampling.NEAREST
        )
        bg = Image.new("RGBA", (84, 72), (18, 22, 30, 255))
        bg.alpha_composite(cell)
        prev.alpha_composite(bg, (470 + i * 92, 260))
    prev.save(PREVIEW)
    print("Preview:", PREVIEW)


if __name__ == "__main__":
    main()
