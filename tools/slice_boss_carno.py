from collections import deque
from dataclasses import dataclass
from pathlib import Path
from PIL import Image, ImageOps

ROOT = Path(__file__).resolve().parent.parent
RAW = ROOT / "assets/art/raw/boss_carno"
OUT = ROOT / "assets/art/common/enemies"
OUT.mkdir(parents=True, exist_ok=True)


@dataclass(frozen=True)
class SheetSpec:
    name: str
    raw_file: str
    raw_rows: int
    raw_cols: int
    out_rows: int
    out_cols: int
    cell_w: int
    cell_h: int
    foot_x: int
    foot_y: int
    target_h: int
    mode: str


SPECS: tuple[SheetSpec, ...] = (
    SheetSpec("boss_carno_idle", "01_carno_idle_raw.png", 3, 6, 4, 6, 360, 256, 180, 224, 212, "4dir"),
    SheetSpec("boss_carno_wake", "02_carno_wake_raw.png", 2, 4, 1, 8, 360, 256, 180, 224, 212, "1dir"),
    SheetSpec("boss_carno_walk", "03_carno_walk_raw.png", 3, 6, 4, 6, 360, 256, 180, 224, 212, "4dir"),
    SheetSpec("boss_carno_charge", "04_carno_charge_raw.png", 3, 6, 4, 6, 384, 256, 192, 224, 212, "4dir"),
    SheetSpec("boss_carno_bite", "05_carno_bite_raw.png", 3, 6, 4, 6, 384, 256, 192, 224, 212, "4dir"),
    SheetSpec("boss_carno_tail_cleave", "06_carno_tail_cleave_raw.png", 3, 6, 4, 6, 384, 256, 192, 224, 212, "4dir"),
    SheetSpec("boss_carno_roar", "07_carno_roar_raw.png", 3, 6, 4, 6, 360, 256, 180, 224, 216, "4dir"),
    SheetSpec("boss_carno_stagger", "08_carno_stagger_raw.png", 3, 4, 4, 4, 360, 256, 180, 224, 212, "4dir"),
    SheetSpec("boss_carno_death", "09_carno_death_raw.png", 2, 4, 1, 8, 384, 256, 192, 224, 212, "1dir"),
    SheetSpec("boss_carno_tamed_body", "10_carno_tamed_raw.png", 3, 6, 4, 6, 384, 256, 192, 224, 212, "4dir"),
)


def is_green_bg(r: int, g: int, b: int) -> bool:
    return g - max(r, b) >= 58 and g >= 115


def chroma_key_green(img: Image.Image) -> Image.Image:
    rgba = img.convert("RGBA")
    w, h = rgba.size
    px = rgba.load()
    visited = [[False] * w for _ in range(h)]
    q: deque[tuple[int, int]] = deque()

    for y in range(h):
        for x in range(w):
            r, g, b, _ = px[x, y]
            if is_green_bg(r, g, b):
                px[x, y] = (0, 0, 0, 0)
                visited[y][x] = True
                q.append((x, y))

    while q:
        x, y = q.popleft()
        for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
            if 0 <= nx < w and 0 <= ny < h and not visited[ny][nx]:
                r, g, b, _ = px[nx, ny]
                if g - max(r, b) >= 42 and g >= 95:
                    visited[ny][nx] = True
                    px[nx, ny] = (0, 0, 0, 0)
                    q.append((nx, ny))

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
                    spill = g - max(r, b)
                    if spill > 22:
                        edits.append((x, y, (0, 0, 0, 0)))
                    elif spill > 8:
                        edits.append((x, y, (r, max(r, b), b, a)))
        for x, y, col in edits:
            px[x, y] = col

    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a == 0:
                continue
            if g - max(r, b) > 16:
                px[x, y] = (r, min(g, max(r, b) + 6), b, a)

    return rgba


def split_fixed_grid(img: Image.Image, rows: int, cols: int) -> list[list[Image.Image]]:
    w, h = img.size
    grid: list[list[Image.Image]] = []
    for r_idx in range(rows):
        y0 = int(round(r_idx * h / rows))
        y1 = int(round((r_idx + 1) * h / rows))
        row: list[Image.Image] = []
        for c_idx in range(cols):
            x0 = int(round(c_idx * w / cols))
            x1 = int(round((c_idx + 1) * w / cols))
            cell = chroma_key_green(img.crop((x0, y0, x1, y1)))
            bb = cell.getbbox()
            assert bb is not None, f"Empty cell at row={r_idx} col={c_idx}"
            row.append(cell.crop(bb))
        grid.append(row)
    return grid


def hind_foot_centroid(im: Image.Image) -> tuple[float, float]:
    w, h = im.size
    px = im.load()
    y_start = int(h * 0.86)
    x_lo = int(w * 0.25)
    x_hi = int(w * 0.78)
    xs: list[int] = []
    ys: list[int] = []
    for y in range(y_start, h):
        for x in range(x_lo, x_hi):
            if px[x, y][3] >= 128:
                xs.append(x)
                ys.append(y)
    if not xs:
        return w * 0.5, float(h - 1)
    cx = (min(xs) + max(xs)) * 0.5
    cy = float(max(ys))
    return cx, cy


def hard_alpha_resize(im: Image.Image, scale: float) -> Image.Image:
    nw = max(1, int(round(im.width * scale)))
    nh = max(1, int(round(im.height * scale)))
    resized = im.resize((nw, nh), Image.Resampling.LANCZOS)
    px = resized.load()
    for y in range(nh):
        for x in range(nw):
            r, g, b, a = px[x, y]
            if a < 128:
                px[x, y] = (0, 0, 0, 0)
            else:
                if g - max(r, b) > 10:
                    g = min(g, max(r, b) + 6)
                px[x, y] = (r, g, b, 255)
    return resized


def extract_emissive_sheet(base_sheet: Image.Image) -> Image.Image:
    w, h = base_sheet.size
    src = base_sheet.load()
    emissive = Image.new("RGB", (w, h), (0, 0, 0))
    dst = emissive.load()
    for y in range(h):
        for x in range(w):
            r, g, b, a = src[x, y]
            if a == 0:
                continue
            not_gold = g <= int(r * 0.72)
            crimson = r >= 115 and (r - g) >= 28 and (r - b) >= 22 and not_gold
            hot_orange = r >= 170 and g >= 75 and (r - b) >= 65 and not_gold
            if crimson or hot_orange:
                boost = min(1.0, max(0.0, (r - 95) / 145.0))
                er = min(255, int(round(r * (0.85 + 0.30 * boost))))
                eg = min(255, int(round(g * (0.60 + 0.35 * boost))))
                eb = min(255, int(round(b * 0.45)))
                dst[x, y] = (er, eg, eb)
    return emissive


def verify_base_sheet(sheet: Image.Image, spec: SheetSpec) -> None:
    expected = (spec.cell_w * spec.out_cols, spec.cell_h * spec.out_rows)
    assert sheet.size == expected, f"{spec.name}: expected {expected}, got {sheet.size}"
    w, h = sheet.size
    px = sheet.load()
    semi = 0
    green_spill = 0
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a not in (0, 255):
                semi += 1
            if a == 255 and (g - max(r, b)) > 16:
                green_spill += 1
    assert semi == 0, f"{spec.name}: found {semi} semi-transparent pixels"
    assert green_spill == 0, f"{spec.name}: found {green_spill} green spill pixels"


def pack_spec(spec: SheetSpec, override_frames: dict[tuple[int, int], Image.Image] | None = None) -> tuple[Image.Image, Image.Image]:
    raw_path = RAW / spec.raw_file
    raw_im = Image.open(raw_path).convert("RGB")
    grid = split_fixed_grid(raw_im, spec.raw_rows, spec.raw_cols)

    if override_frames:
        for (r_idx, c_idx), replacement in override_frames.items():
            ref_row_h = sorted(im.height for im in grid[r_idx])[len(grid[r_idx]) // 2]
            if replacement.height != ref_row_h:
                ratio = float(ref_row_h) / float(replacement.height)
                replacement = replacement.resize(
                    (max(1, int(round(replacement.width * ratio))), ref_row_h),
                    Image.Resampling.LANCZOS,
                )
            grid[r_idx][c_idx] = replacement

    if spec.mode == "4dir":
        rows: list[list[Image.Image]] = [
            grid[0],
            grid[1],
            grid[2],
            [im.transpose(Image.Transpose.FLIP_LEFT_RIGHT) for im in grid[1]],
        ]
    else:
        flat = [im for row in grid for im in row]
        rows = [flat]

    all_frames = [im for row in rows for im in row]
    ref_h = sorted(im.height for im in all_frames)[len(all_frames) // 2]
    scale = float(spec.target_h) / float(ref_h)
    max_w = max(im.width * scale for im in all_frames)
    max_h = max(im.height * scale for im in all_frames)
    if max_w > spec.cell_w - 8:
        scale *= (spec.cell_w - 8) / max_w
    if max_h > spec.cell_h - 8:
        scale *= (spec.cell_h - 8) / max_h

    sheet = Image.new("RGBA", (spec.cell_w * spec.out_cols, spec.cell_h * spec.out_rows), (0, 0, 0, 0))
    foot_xs: list[float] = []
    foot_ys: list[float] = []

    for r_idx, row in enumerate(rows):
        for c_idx, frame in enumerate(row):
            scaled = hard_alpha_resize(frame, scale)
            fcx, fcy = hind_foot_centroid(scaled)
            dx = max(4, min(spec.cell_w - scaled.width - 4, int(round(spec.foot_x - fcx))))
            dy = max(4, min(spec.cell_h - scaled.height - 4, int(round(spec.foot_y - fcy))))
            sheet.alpha_composite(scaled, (c_idx * spec.cell_w + dx, r_idx * spec.cell_h + dy))
            if r_idx == 1 or spec.mode == "1dir":
                foot_xs.append(dx + fcx)
                foot_ys.append(dy + fcy)

    verify_base_sheet(sheet, spec)
    if spec.name == "boss_carno_idle" and foot_xs:
        drift_x = max(foot_xs) - min(foot_xs)
        drift_y = max(foot_ys) - min(foot_ys)
        assert drift_x <= 2.0 and drift_y <= 2.0, f"Idle foot drift too high: dx={drift_x:.1f}, dy={drift_y:.1f}"

    emissive = extract_emissive_sheet(sheet)
    out_base = OUT / f"{spec.name}.png"
    out_emissive = OUT / f"{spec.name}_emissive.png"
    sheet.save(out_base, compress_level=9)
    emissive.save(out_emissive, compress_level=9)
    print(f"Saved {out_base.name} {sheet.size} + {out_emissive.name}")
    return sheet, emissive


def build_preview(built: dict[str, tuple[Image.Image, Image.Image]]) -> None:
    floor_sheet = Image.open(ROOT / "assets/art/floor01/tiles/floor_flagstones.png").convert("RGBA")
    hero_sheet = Image.open(ROOT / "assets/art/common/hero/hero_idle.png").convert("RGBA")
    hero_s = hero_sheet.crop((0, 0, 64, 96))

    cw, ch = 1792, 918
    canvas = Image.new("RGBA", (cw, ch), (20, 24, 30, 255))
    for ty in range(0, ch, 54):
        for tx in range(0, cw, 64):
            idx = ((tx // 64) * 3 + (ty // 54) * 5) % 8
            tile = floor_sheet.crop((idx * 64, 0, (idx + 1) * 64, 54))
            canvas.alpha_composite(tile, (tx, ty))

    canvas.alpha_composite(hero_s, (36, 244 - 96))
    if "boss_carno_idle" in built:
        idle_base, idle_em = built["boss_carno_idle"]
        for d_idx in range(4):
            cell = idle_base.crop((0, d_idx * 256, 360, (d_idx + 1) * 256))
            canvas.alpha_composite(cell, (75 + d_idx * 320, 20))
        em_cell = idle_em.crop((0, 256, 360, 512)).convert("RGBA")
        canvas.paste(em_cell, (1410, 20))

    if "boss_carno_wake" in built:
        wake_base, wake_em = built["boss_carno_wake"]
        for idx, f_idx in enumerate((0, 2, 4, 5, 7)):
            cell = wake_base.crop((f_idx * 360, 0, (f_idx + 1) * 360, 256))
            canvas.alpha_composite(cell, (idx * 280, 290))
        canvas.paste(wake_em.crop((5 * 360, 0, 6 * 360, 256)).convert("RGBA"), (1410, 580))

    top = canvas.crop((0, 0, 1400, 300))
    grey = ImageOps.grayscale(top).convert("RGBA")
    canvas.paste(grey, (0, 580))

    out_preview = RAW / "_preview_check.png"
    canvas.save(out_preview)
    print("Saved preview:", out_preview)


def main() -> None:
    built: dict[str, tuple[Image.Image, Image.Image]] = {}
    wake_override_f6: Image.Image | None = None
    wake_raw = RAW / "02_carno_wake_raw.png"
    if wake_raw.exists():
        wake_grid = split_fixed_grid(Image.open(wake_raw).convert("RGB"), 2, 4)
        wake_override_f6 = wake_grid[1][2]

    for spec in SPECS:
        raw_path = RAW / spec.raw_file
        if not raw_path.exists():
            print(f"Skipping missing raw sheet: {spec.raw_file}")
            continue
        overrides = None
        if spec.name == "boss_carno_idle" and wake_override_f6 is not None:
            overrides = {(0, 4): wake_override_f6}
        built[spec.name] = pack_spec(spec, overrides)

    if built:
        build_preview(built)


if __name__ == "__main__":
    main()
