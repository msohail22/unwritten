import sys
from pathlib import Path
from PIL import Image

RAW = Path(__file__).resolve().parent.parent / "assets/art/raw/floor01"
OUT = Path(__file__).resolve().parent.parent / "assets/art"
OUT_MAP = {
    "01_floor_flagstone.png": "unused/old_floor_flagstone.png",
    "02_floor_edge_shadow.png": "floor01/tiles/floor_edge_shadow.png",
    "03_wall_top.png": "floor01/tiles/wall_top.png",
    "04_wall_front_face.png": "floor01/tiles/wall_front_face.png",
    "05_wall_face_base.png": "floor01/tiles/wall_face_base.png",
    "06_wall_lit_rim.png": "floor01/tiles/wall_lit_rim.png",
    "07_wall_corners.png": "unused/wall_corners.png",
    "08_water.png": "floor01/tiles/water.png",
    "09_pit.png": "floor01/tiles/pit.png",
    "10_inscription_slab.png": "floor01/props/inscription_slab.png",
    "11_12_pressure_plate_and_gate.png": "floor01/props/pressure_plate_and_gate.png",
    "13_14_exit_arch_and_monolith.png": "floor01/props/exit_arch_and_monolith.png",
    "15_16_17_pillars.png": "floor01/props/pillars.png",
    "18_19_20_sarcophagus_grave_gargoyle.png": "floor01/props/sarcophagus_grave_gargoyle.png",
    "21_22_23_24_torch_brazier_alcove_rubble.png": "floor01/props/wall_alcove_props.png",
    "21_wall_torch_animated.png": "floor01/props/wall_torch.png",
    "22_floor_brazier_animated.png": "floor01/props/floor_brazier.png",
    "24_27_rubble_blocks_moss.png": "floor01/props/rubble_scatter.png",
    "25_stairs.png": "floor01/tiles/stairs.png",
    "27_moss_tufts.png": "floor01/props/moss_tufts.png",
    "28_29_30_radial_lights.png": "common/fx/radial_lights.png",
    "31_32_dust_motes_and_rune_decals.png": "common/fx/dust_motes_and_runes.png",
    "33_nameless_walk_sheet.png": "common/hero/hero_walk.png",
    "34_nameless_idle_sheet.png": "common/hero/hero_idle.png",
    "35_36_37_motion_overlays.png": "common/fx/motion_overlays.png",
    "38_spell_box_frame.png": "common/ui/spell_box_frame.png",
    "39_minimap_frame.png": "common/ui/minimap_frame.png",
    "40_minimap_room_blobs.png": "unused/minimap_room_blobs.png",
    "41_bitmap_font_sheet.png": "common/ui/bitmap_font.png",
    "50_side_walls.png": "floor01/tiles/side_walls.png",
    "50_side_torches_left.png": "floor01/props/side_torches_left.png",
    "50_side_torches_right.png": "floor01/props/side_torches_right.png",
    "51_broken_walls_top.png": "floor01/tiles/broken_walls_top.png",
    "51_cutaway_walls.png": "floor01/tiles/cutaway_walls.png",
    "51_ruin_rubble.png": "floor01/props/ruin_rubble.png",
    "52_wall_pilasters.png": "floor01/props/wall_pilasters.png",
    "53_glowing_rune_exit_arch.png": "floor01/props/glowing_rune_exit_arch.png",
    "54_seamless_floor_flagstones.png": "floor01/tiles/floor_flagstones.png",
    "55_gargoyles_side.png": "floor01/props/gargoyles_side.png",
}
ALPHA_MIN = 24


WATERMARK_PATCH = {
    "28_29_30_radial_lights.png",
    "08_water.png",
    "09_pit.png",
    "03_wall_top.png",
    "04_wall_front_face.png",
}
WATERMARK_CLEAR = {
    "18_19_20_sarcophagus_grave_gargoyle.png",
    "34_nameless_idle_sheet.png",
    "50_side_walls_and_torches.png",
}
OPAQUE_BG = {
    "01_floor_flagstone.png": (24, 30, 38, 255),
    "54_seamless_floor_flagstones.png": (24, 30, 38, 255),
    "03_wall_top.png": (20, 26, 34, 255),
}


def scrub(img, path):
    name = Path(path).name
    w, h = img.size
    if name in WATERMARK_CLEAR:
        rx = 0.88 if name == "50_side_walls_and_torches.png" else 0.90
        ry = 0.76 if name == "50_side_walls_and_torches.png" else 0.72
        x0, y0 = int(w * rx), int(h * ry)
        clear = Image.new("RGBA", (w - x0, h - y0), (0, 0, 0, 0))
        img.paste(clear, (x0, y0))
        return img
    if name not in WATERMARK_PATCH:
        return img
    x0, y0 = int(w * 0.86), int(h * 0.68)
    patch = img.transpose(Image.FLIP_TOP_BOTTOM).crop((x0, y0, w, h))
    img.paste(patch, (x0, y0))
    return img


def alpha_columns(img):
    a = img.getchannel("A")
    w, h = a.size
    px = a.load()
    cols = []
    for x in range(w):
        hit = False
        for y in range(0, h, 2):
            if px[x, y] >= ALPHA_MIN:
                hit = True
                break
        cols.append(hit)
    return cols


def runs(flags, min_len):
    out = []
    start = None
    for i, f in enumerate(flags):
        if f and start is None:
            start = i
        elif not f and start is not None:
            if i - start >= min_len:
                out.append((start, i))
            start = None
    if start is not None and len(flags) - start >= min_len:
        out.append((start, len(flags)))
    return out


def alpha_rows(img):
    a = img.getchannel("A")
    w, h = a.size
    px = a.load()
    out = []
    for y in range(h):
        hit = False
        for x in range(0, w, 2):
            if px[x, y] >= ALPHA_MIN:
                hit = True
                break
        out.append(hit)
    return out


def tight(img):
    sub = img.crop(img.getbbox()) if img.getbbox() else img
    rs = runs(alpha_rows(sub), 4)
    if not rs:
        return sub
    y0, y1 = max(rs, key=lambda r: r[1] - r[0])
    sub = sub.crop((0, y0, sub.width, y1))
    cs = runs(alpha_columns(sub), 4)
    if cs:
        x0, x1 = max(cs, key=lambda r: r[1] - r[0])
        sub = sub.crop((x0, 0, x1, sub.height))
    return sub


def cells_by_columns(path, expect):
    img = scrub(Image.open(path).convert("RGBA"), path)
    spans = runs(alpha_columns(img), max(8, img.width // 200))
    spans.sort(key=lambda s: s[1] - s[0], reverse=True)
    spans = sorted(spans[:expect])
    return [tight(img.crop((x0, 0, x1, img.height))) for x0, x1 in spans]


def cells_by_grid(path, cols, rows, crop=False):
    img = scrub(Image.open(path).convert("RGBA"), path)
    if crop:
        img = img.crop(img.getbbox())
    cw, ch = img.width // cols, img.height // rows
    out = []
    for r in range(rows):
        for c in range(cols):
            out.append(img.crop((c * cw, r * ch, (c + 1) * cw, (r + 1) * ch)))
    return out


def fit(cell, tw, th, fill):
    if fill == "raw":
        return cell.resize((tw, th), Image.LANCZOS)
    if fill == "glyph":
        canvas = Image.new("RGBA", (tw, th), (0, 0, 0, 0))
        if cell.getbbox() is None:
            return canvas
        g = tight(cell)
        s = min((tw - 1) / g.width, (th - 1) / g.height)
        nw = max(1, round(g.width * s))
        nh = max(1, round(g.height * s))
        g = g.resize((nw, nh), Image.LANCZOS)
        canvas.paste(g, ((tw - nw) // 2, (th - nh) // 2), g)
        return canvas
    cell = tight(cell)
    if fill:
        return cell.resize((tw, th), Image.LANCZOS)
    s = min(tw / cell.width, th / cell.height)
    nw = max(1, round(cell.width * s))
    nh = max(1, round(cell.height * s))
    small = cell.resize((nw, nh), Image.LANCZOS)
    canvas = Image.new("RGBA", (tw, th), (0, 0, 0, 0))
    canvas.paste(small, ((tw - nw) // 2, th - nh), small)
    return canvas


def cells_by_row_band(path, band_index, expect):
    img = scrub(Image.open(path).convert("RGBA"), path)
    bands = runs(alpha_rows(img), max(8, img.height // 80))
    y0, y1 = bands[band_index]
    row = img.crop((0, y0, img.width, y1))
    spans = runs(alpha_columns(row), max(8, img.width // 200))
    spans.sort(key=lambda s: s[1] - s[0], reverse=True)
    spans = sorted(spans[:expect])
    return [tight(row.crop((x0, 0, x1, row.height))) for x0, x1 in spans]


def strip(cells, tw, th, name, fill=False):
    sheet = Image.new("RGBA", (tw * len(cells), th), (0, 0, 0, 0))
    bg_color = OPAQUE_BG.get(name)
    for i, c in enumerate(cells):
        fitted = fit(c, tw, th, fill)
        if bg_color is not None:
            backing = Image.new("RGBA", (tw, th), bg_color)
            backing.alpha_composite(fitted)
            fitted = backing
        sheet.paste(fitted, (i * tw, 0))
    out_path = OUT / OUT_MAP[name]
    out_path.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(out_path)
    print(f"{OUT_MAP[name]:48s} {len(cells)} cells  {sheet.width}x{sheet.height}")


FILL = {
    "07_wall_corners.png",
    "03_wall_top.png",
    "08_water.png",
    "09_pit.png",
    "05_wall_face_base.png",
    "28_29_30_radial_lights.png",
    "10_inscription_slab.png",
    "01_floor_flagstone.png",
    "54_seamless_floor_flagstones.png",
    "02_floor_edge_shadow.png",
    "04_wall_front_face.png",
    "06_wall_lit_rim.png",
}

JOBS_ROW = [
    ("01_floor_flagstone.png", 6, 64, 54),
    ("02_floor_edge_shadow.png", 1, 64, 24),
    ("03_wall_top.png", 4, 64, 54),
    ("04_wall_front_face.png", 4, 64, 58),
    ("06_wall_lit_rim.png", 1, 64, 10),
    ("07_wall_corners.png", 4, 64, 58),
    ("10_inscription_slab.png", 4, 64, 54),
    ("11_12_pressure_plate_and_gate.png", 4, 64, 54),
    ("25_stairs.png", 4, 64, 54),
    ("21_wall_torch_animated.png", 8, 32, 54),
    ("22_floor_brazier_animated.png", 8, 64, 86),
    ("31_32_dust_motes_and_rune_decals.png", 5, 64, 64),
    ("35_36_37_motion_overlays.png", 5, 64, 54),
    ("40_minimap_room_blobs.png", 4, 32, 32),
]

def font_cells(path):
    img = scrub(Image.open(path).convert("RGBA"), path)
    img = img.crop(img.getbbox())
    bands = runs(alpha_rows(img), 4)
    out = []
    counts = []
    for y0, y1 in bands:
        row = img.crop((0, y0, img.width, y1))
        cs = runs(alpha_columns(row), 2)
        counts.append(len(cs))
        for x0, x1 in cs:
            out.append(row.crop((x0, 0, x1, row.height)))
    print("font rows:", counts)
    return out


JOBS_PROP = [
    ("13_14_exit_arch_and_monolith.png", 4, 192, 256),
    ("18_19_20_sarcophagus_grave_gargoyle.png", 4, 128, 86),
    ("21_22_23_24_torch_brazier_alcove_rubble.png", 4, 64, 86),
]


def strip_uniform(cells, tw, th, name):
    tight_cells = [tight(c) for c in cells]
    upright = [tight_cells[0], tight_cells[1], tight_cells[3]]
    s_up = min(tw / max(c.width for c in upright), th / max(c.height for c in upright))
    sheet = Image.new("RGBA", (tw * len(tight_cells), th), (0, 0, 0, 0))
    for i, c in enumerate(tight_cells):
        s = min(tw / c.width, th / c.height) if i == 2 else s_up
        nw = max(1, round(c.width * s))
        nh = max(1, round(c.height * s))
        small = c.resize((nw, nh), Image.LANCZOS)
        sheet.paste(small, (i * tw + (tw - nw) // 2, th - nh), small)
    out_path = OUT / OUT_MAP[name]
    out_path.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(out_path)
    print(f"{OUT_MAP[name]:48s} {len(tight_cells)} cells  {sheet.width}x{sheet.height}")

def strip_hero(cells, tw, th, name):
    tight_cells = [tight(c) for c in cells]
    s = min(tw / max(c.width for c in tight_cells), th / max(c.height for c in tight_cells))
    sheet = Image.new("RGBA", (tw * len(tight_cells), th), (0, 0, 0, 0))
    for i, c in enumerate(tight_cells):
        nw = max(1, round(c.width * s))
        nh = max(1, round(c.height * s))
        small = c.resize((nw, nh), Image.LANCZOS)
        sheet.paste(small, (i * tw + (tw - nw) // 2, th - nh), small)
    out_path = OUT / OUT_MAP[name]
    out_path.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(out_path)
    print(f"{OUT_MAP[name]:48s} {len(tight_cells)} cells  {sheet.width}x{sheet.height}")


if __name__ == "__main__":
    for name, n, tw, th in JOBS_ROW + JOBS_PROP:
        p = RAW / name
        if not p.exists():
            print(f"MISSING {name}", file=sys.stderr)
            continue
        strip(cells_by_columns(p, n), tw, th, name, name in FILL)
    strip(cells_by_grid(RAW / "05_wall_face_base.png", 4, 1, True), 64, 22,
          "05_wall_face_base.png", "raw")
    strip(cells_by_row_band(RAW / "24_27_rubble_blocks_moss.png", 0, 7)[:3], 48, 36,
          "24_27_rubble_blocks_moss.png")
    strip(cells_by_row_band(RAW / "24_27_rubble_blocks_moss.png", 1, 4), 42, 32,
          "27_moss_tufts.png")
    walk_cells = cells_by_grid(RAW / "33_nameless_walk_sheet.png", 4, 4)
    walk_cells[12:16] = [c.transpose(Image.FLIP_LEFT_RIGHT) for c in walk_cells[4:8]]
    strip_hero(walk_cells, 64, 96, "33_nameless_walk_sheet.png")
    strip_hero(cells_by_grid(RAW / "34_nameless_idle_sheet.png", 4, 2, True), 64, 96,
               "34_nameless_idle_sheet.png")
    strip(font_cells(RAW / "41_bitmap_font_sheet.png"), 20, 20,
          "41_bitmap_font_sheet.png", "glyph")
    strip(cells_by_grid(RAW / "28_29_30_radial_lights.png", 3, 1), 256, 256,
          "28_29_30_radial_lights.png", "raw")
    strip(cells_by_columns(RAW / "38_spell_box_frame.png", 1), 420, 64,
          "38_spell_box_frame.png", True)
    strip(cells_by_columns(RAW / "39_minimap_frame.png", 1), 320, 200,
          "39_minimap_frame.png", True)

    side_raw = cells_by_row_band(RAW / "50_side_walls_and_torches.png", 0, 8)
    side_strips = []
    for i, c in enumerate(side_raw):
        cw, ch = c.size
        if i < 4:
            side_strips.append(c.crop((0, 92, 56, 224)))
        else:
            side_strips.append(c.crop((cw - 56, 92, cw, 224)))
    strip_uniform(cells_by_columns(RAW / "15_16_17_pillars.png", 4), 128, 192,
                  "15_16_17_pillars.png")
    strip(side_strips, 52, 108, "50_side_walls.png", "raw")
    strip(cells_by_row_band(RAW / "50_side_walls_and_torches.png", 1, 5)[1:], 48, 82,
          "50_side_torches_left.png")
    strip(cells_by_row_band(RAW / "50_side_walls_and_torches.png", 2, 5)[1:], 48, 82,
          "50_side_torches_right.png")

    strip(cells_by_row_band(RAW / "51_broken_and_cutaway_walls.png", 0, 4), 192, 128,
          "51_broken_walls_top.png")
    strip(cells_by_row_band(RAW / "51_broken_and_cutaway_walls.png", 1, 4), 192, 108,
          "51_cutaway_walls.png")
    strip(cells_by_row_band(RAW / "51_broken_and_cutaway_walls.png", 2, 4)[:3], 144, 82,
          "51_ruin_rubble.png")

    strip(cells_by_columns(RAW / "52_wall_pilasters.png", 4)[:3], 64, 156,
          "52_wall_pilasters.png", "raw")

    arches = cells_by_columns(RAW / "53_glowing_rune_exit_arch.png", 3)
    arch2 = arches[2].copy()
    aw, ah = arch2.size
    corner = arch2.crop((0, ah - 96, 96, ah)).transpose(Image.FLIP_LEFT_RIGHT)
    arch2.paste(corner, (aw - 96, ah - 96))
    arches[2] = arch2
    strip(arches, 192, 256, "53_glowing_rune_exit_arch.png")

    floors_r0 = cells_by_row_band(RAW / "54_seamless_floor_flagstones.png", 0, 4)
    floors_r1 = cells_by_row_band(RAW / "54_seamless_floor_flagstones.png", 1, 4)
    rune_tile = floors_r1[3].copy()
    rw, rh = rune_tile.size
    rpatch = rune_tile.crop((rw - 80, 0, rw, 80)).transpose(Image.FLIP_TOP_BOTTOM)
    rune_tile.paste(rpatch, (rw - 80, rh - 80))
    floors_r1[3] = rune_tile
    strip(floors_r0 + floors_r1, 64, 54, "54_seamless_floor_flagstones.png", True)

    gargs = cells_by_row_band(RAW / "55_side_oriented_sarcophagus_gargoyle.png", 1, 4)
    gargs[3] = gargs[2].transpose(Image.FLIP_LEFT_RIGHT)
    strip(gargs, 86, 128, "55_gargoyles_side.png")

    pit_raw = Image.open(RAW / "56_pit_9slice.png").convert("RGBA")
    pit_patch = pit_raw.crop((64, 832, 224, 992)).transpose(Image.FLIP_LEFT_RIGHT)
    pit_raw.paste(pit_patch, (800, 832))
    pit_xs = [108, 366, 658, 916]
    pit_ys = [108, 412, 662, 916]
    pit_cells = []
    fade = 5
    for r in range(3):
        for c in range(3):
            tile = pit_raw.crop((pit_xs[c], pit_ys[r], pit_xs[c + 1], pit_ys[r + 1]))
            tile = tile.resize((64, 54), Image.LANCZOS)
            px = tile.load()
            for y in range(54):
                for x in range(64):
                    a = 1.0
                    if r == 0 and y < fade:
                        a = min(a, y / fade)
                    if r == 2 and y >= 54 - fade:
                        a = min(a, (53 - y) / fade)
                    if c == 0 and x < fade:
                        a = min(a, x / fade)
                    if c == 2 and x >= 64 - fade:
                        a = min(a, (63 - x) / fade)
                    if a < 1.0:
                        rv, gv, bv, av = px[x, y]
                        px[x, y] = (rv, gv, bv, int(av * a))
            pit_cells.append(tile)
    strip(pit_cells, 64, 54, "09_pit.png", "raw")

    water_raw = Image.open(RAW / "57_water_9slice.png").convert("RGBA")
    water_patch = water_raw.crop((64, 832, 224, 992)).transpose(Image.FLIP_LEFT_RIGHT)
    water_raw.paste(water_patch, (800, 832))
    water_xs = [120, 384, 640, 904]
    water_ys = [120, 384, 640, 904]
    water_cells = []
    for r in range(3):
        for c in range(3):
            tile = water_raw.crop((water_xs[c], water_ys[r], water_xs[c + 1], water_ys[r + 1]))
            tile = tile.resize((64, 54), Image.LANCZOS)
            px = tile.load()
            for y in range(54):
                for x in range(64):
                    a = 1.0
                    if r == 0 and y < fade:
                        a = min(a, y / fade)
                    if r == 2 and y >= 54 - fade:
                        a = min(a, (53 - y) / fade)
                    if c == 0 and x < fade:
                        a = min(a, x / fade)
                    if c == 2 and x >= 64 - fade:
                        a = min(a, (63 - x) / fade)
                    if a < 1.0:
                        rv, gv, bv, av = px[x, y]
                        px[x, y] = (rv, gv, bv, int(av * a))
            water_cells.append(tile)
    strip(water_cells, 64, 54, "08_water.png", "raw")
