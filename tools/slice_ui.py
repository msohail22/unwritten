from collections import deque
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

RAW = Path("assets/art/raw/ui")
OUT = Path("assets/art/common/ui")
OUT_FX = Path("assets/art/common/fx")
OUT_UNUSED = Path("assets/art/unused")
OUT.mkdir(parents=True, exist_ok=True)
OUT_FX.mkdir(parents=True, exist_ok=True)
OUT_UNUSED.mkdir(parents=True, exist_ok=True)


def make_backdrop() -> None:
    im = Image.open(RAW / "01_title_backdrop.jpg").convert("RGB")
    w, h = im.size
    x0, y0, x1, y1 = 1190, 602, 1262, 674
    mirror = im.crop((w - x1, y0, w - x0, y1)).transpose(Image.FLIP_LEFT_RIGHT)
    pw, ph = x1 - x0, y1 - y0
    mask = Image.new("L", (pw, ph), 255)
    mpx = mask.load()
    feather = 10
    for y in range(ph):
        for x in range(pw):
            d = min(x, pw - 1 - x, y, ph - 1 - y)
            if d < feather:
                mpx[x, y] = int(255 * d / feather)
    im.paste(mirror, (x0, y0), mask)
    im = im.resize((1920, 1080), Image.Resampling.LANCZOS)
    im.save(OUT / "title_backdrop.png")


def extract_on_black(
    src_path: Path,
    dst_path: Path,
    sparkle_box: tuple[int, int, int, int],
    target_h: int,
    square_size: int | None = None,
) -> None:
    im = Image.open(src_path).convert("RGB")
    w, h = im.size
    px = im.load()

    sx0, sy0, sx1, sy1 = sparkle_box
    for y in range(sy0, min(h, sy1)):
        for x in range(sx0, min(w, sx1)):
            px[x, y] = (0, 0, 0)

    is_bg = [[False] * w for _ in range(h)]
    q: deque[tuple[int, int]] = deque()
    seed_thresh = 24
    for x in range(w):
        for y in (0, h - 1):
            if max(px[x, y]) <= seed_thresh and not is_bg[y][x]:
                is_bg[y][x] = True
                q.append((x, y))
    for y in range(h):
        for x in (0, w - 1):
            if max(px[x, y]) <= seed_thresh and not is_bg[y][x]:
                is_bg[y][x] = True
                q.append((x, y))

    while q:
        cx, cy = q.popleft()
        for nx, ny in ((cx - 1, cy), (cx + 1, cy), (cx, cy - 1), (cx, cy + 1)):
            if 0 <= nx < w and 0 <= ny < h and not is_bg[ny][nx]:
                if max(px[nx, ny]) <= 26:
                    is_bg[ny][nx] = True
                    q.append((nx, ny))

    visited = [[False] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            if is_bg[y][x] or visited[y][x] or max(px[x, y]) > 22:
                continue
            comp: list[tuple[int, int]] = []
            cq: deque[tuple[int, int]] = deque([(x, y)])
            visited[y][x] = True
            while cq:
                cx, cy = cq.popleft()
                comp.append((cx, cy))
                for nx, ny in ((cx - 1, cy), (cx + 1, cy), (cx, cy - 1), (cx, cy + 1)):
                    if 0 <= nx < w and 0 <= ny < h and not is_bg[ny][nx] and not visited[ny][nx]:
                        if max(px[nx, ny]) <= 28:
                            visited[ny][nx] = True
                            cq.append((nx, ny))
            if len(comp) >= 120:
                for cx, cy in comp:
                    is_bg[cy][cx] = True

    rgba = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    opx = rgba.load()
    near_bg = [[False] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            if is_bg[y][x]:
                continue
            for dy in range(-4, 5):
                for dx in range(-4, 5):
                    nx, ny = x + dx, y + dy
                    if 0 <= nx < w and 0 <= ny < h and is_bg[ny][nx]:
                        near_bg[y][x] = True
                        break
                if near_bg[y][x]:
                    break

    for y in range(h):
        for x in range(w):
            if is_bg[y][x]:
                continue
            r, g, b = px[x, y]
            if near_bg[y][x]:
                m = max(r, g, b)
                if m <= 16:
                    continue
                alpha = min(255, int((m - 14) * 255 / 64))
                if alpha <= 0:
                    continue
                scale = min(2.4, 255.0 / max(alpha, 1))
                opx[x, y] = (
                    min(255, int(r * scale)),
                    min(255, int(g * scale)),
                    min(255, int(b * scale)),
                    alpha,
                )
            else:
                opx[x, y] = (r, g, b, 255)

    bbox = rgba.getbbox()
    if bbox:
        pad = 8
        crop = rgba.crop(
            (
                max(0, bbox[0] - pad),
                max(0, bbox[1] - pad),
                min(w, bbox[2] + pad),
                min(h, bbox[3] + pad),
            )
        )
    else:
        crop = rgba

    cw, ch = crop.size
    if square_size is not None:
        scale = (square_size - 24) / max(cw, ch)
        nw, nh = max(1, int(round(cw * scale))), max(1, int(round(ch * scale)))
        resized = crop.resize((nw, nh), Image.Resampling.LANCZOS)
        canvas = Image.new("RGBA", (square_size, square_size), (0, 0, 0, 0))
        canvas.paste(resized, ((square_size - nw) // 2, (square_size - nh) // 2), resized)
        canvas.save(dst_path)
    else:
        scale = target_h / ch
        nw = max(1, int(round(cw * scale)))
        resized = crop.resize((nw, target_h), Image.Resampling.LANCZOS)
        resized.save(dst_path)


def make_serif_font() -> None:
    font_path = Path("/usr/share/fonts/noto/NotoSerif-Medium.ttf")
    if not font_path.exists():
        font_path = Path("/usr/share/fonts/liberation/LiberationSerif-Regular.ttf")
    font = ImageFont.truetype(str(font_path), 38)

    cols, rows = 16, 6
    cell_w, cell_h = 48, 64
    atlas = Image.new("RGBA", (cols * cell_w, rows * cell_h), (0, 0, 0, 0))
    draw = ImageDraw.Draw(atlas)
    widths: list[int] = []

    for code in range(32, 127):
        idx = code - 32
        gx = (idx % cols) * cell_w
        gy = (idx // cols) * cell_h
        ch = chr(code)
        adv = int(round(font.getlength(ch)))
        widths.append(max(6, min(cell_w - 2, adv)))
        if ch != " ":
            draw.text((gx + 4, gy + 8), ch, font=font, fill=(255, 255, 255, 255))

    atlas.save(OUT / "serif_font.png")
    (OUT / "serif_font_widths.txt").write_text(" ".join(str(v) for v in widths) + "\n")


def make_intro_slides() -> None:
    x0, y0, x1, y1 = 1190, 602, 1262, 674
    pw, ph = x1 - x0, y1 - y0
    mask = Image.new("L", (pw, ph), 255)
    mpx = mask.load()
    feather = 12
    for y in range(ph):
        for x in range(pw):
            d = min(x, pw - 1 - x, y, ph - 1 - y)
            if d < feather:
                mpx[x, y] = int(255 * d / feather)

    for i in range(1, 5):
        im = Image.open(RAW / f"intro_0{i}.jpg").convert("RGB")
        patch = im.crop((x0 - pw, y0, x0, y1))
        im.paste(patch, (x0, y0), mask)
        im = im.resize((1920, 1080), Image.Resampling.LANCZOS)
        im.save(OUT / f"intro_0{i}.png")


def make_coins() -> None:
    im = Image.open(RAW / "coins_sheet.png").convert("RGBA")
    w, h = im.size
    px = im.load()

    def split_row(y0: int, y1: int, merge_gap: int = 16) -> list[tuple[int, int, int, int]]:
        col_has = [any(px[x, y][3] > 20 for y in range(y0, y1)) for x in range(w)]
        spans: list[tuple[int, int]] = []
        in_c = False
        sx = 0
        for x, v in enumerate(col_has):
            if v and not in_c:
                sx = x
                in_c = True
            elif not v and in_c:
                if spans and sx - spans[-1][1] <= merge_gap:
                    spans[-1] = (spans[-1][0], x)
                else:
                    spans.append((sx, x))
                in_c = False
        if in_c:
            spans.append((sx, w))
        boxes: list[tuple[int, int, int, int]] = []
        for x0, x1 in spans:
            if x1 - x0 <= 6:
                continue
            crop = im.crop((x0, y0, x1, y1))
            bb = crop.getbbox()
            if bb:
                boxes.append((x0 + bb[0], y0 + bb[1], x0 + bb[2], y0 + bb[3]))
        return boxes

    def pack_strip(
        boxes: list[tuple[int, int, int, int]], cell: int, pad: int, out_path: Path
    ) -> None:
        max_dim = max(max(b[2] - b[0], b[3] - b[1]) for b in boxes)
        scale = (cell - pad * 2) / max_dim
        strip = Image.new("RGBA", (cell * len(boxes), cell), (0, 0, 0, 0))
        for idx, b in enumerate(boxes):
            crop = im.crop(b)
            nw = max(1, int(round(crop.width * scale)))
            nh = max(1, int(round(crop.height * scale)))
            rs = crop.resize((nw, nh), Image.Resampling.LANCZOS)
            ox = idx * cell + (cell - nw) // 2
            oy = (cell - nh) // 2
            strip.paste(rs, (ox, oy), rs)
        strip.save(out_path)

    spin_boxes = split_row(44, 166)
    pack_strip(spin_boxes, 48, 4, OUT_FX / "coin_spin.png")

    burst_boxes = split_row(524, 666, merge_gap=24)[:5]
    pack_strip(burst_boxes, 48, 2, OUT_FX / "coin_pickup.png")

    pouch_boxes = split_row(364, 498, merge_gap=16)
    pack_strip([pouch_boxes[3]], 48, 2, OUT_UNUSED / "coin_hud_icon.png")


def make_cursor() -> None:
    scale = 4
    sz = 40
    big = Image.new("RGBA", (sz * scale, sz * scale), (0, 0, 0, 0))
    draw = ImageDraw.Draw(big)

    def pt(x: float, y: float) -> tuple[float, float]:
        return (x * scale, y * scale)

    shadow = [pt(5, 6), pt(30, 17), pt(21, 21), pt(26, 33), pt(22, 35), pt(17, 23), pt(12, 32)]
    draw.polygon(shadow, fill=(5, 7, 11, 130))

    outline = [
        pt(2.5, 2.5),
        pt(29.5, 14.5),
        pt(20.0, 19.0),
        pt(25.5, 31.5),
        pt(20.5, 34.0),
        pt(15.0, 21.5),
        pt(9.5, 30.5),
    ]
    draw.polygon(outline, fill=(14, 18, 26, 255))

    left_face = [pt(4.5, 4.5), pt(15.5, 19.5), pt(10.8, 27.2)]
    draw.polygon(left_face, fill=(246, 214, 176, 255))

    right_face = [pt(4.5, 4.5), pt(26.2, 14.6), pt(17.8, 18.6), pt(15.5, 19.5)]
    draw.polygon(right_face, fill=(176, 142, 98, 255))

    tail_left = [pt(15.5, 19.5), pt(17.2, 18.8), pt(21.4, 31.8), pt(20.6, 32.2)]
    draw.polygon(tail_left, fill=(226, 192, 144, 255))

    tail_right = [pt(17.2, 18.8), pt(18.6, 18.2), pt(23.8, 30.8), pt(21.4, 31.8)]
    draw.polygon(tail_right, fill=(134, 108, 76, 255))

    spine = [pt(4.5, 4.5), pt(15.5, 19.5)]
    draw.line(spine, fill=(255, 240, 212, 255), width=scale)

    gem = [pt(15.2, 16.0), pt(17.5, 18.3), pt(15.2, 20.6), pt(12.9, 18.3)]
    draw.polygon(gem, fill=(255, 232, 174, 255))

    out = big.resize((sz, sz), Image.Resampling.LANCZOS)
    out.save(OUT / "cursor.png")


def make_hud_iron_seals() -> None:
    im = Image.open(RAW / "hud_iron_seals.png").convert("RGBA")
    w, h = im.size
    px = im.load()

    for y in range(600, h):
        for x in range(1185, w):
            px[x, y] = (0, 0, 0, 0)

    if px[0, 0][3] > 200 and max(px[0, 0][:3]) <= 24:
        is_bg = [[False] * w for _ in range(h)]
        q: deque[tuple[int, int]] = deque()
        for x in range(w):
            for y in (0, h - 1):
                if max(px[x, y][:3]) <= 24 and not is_bg[y][x]:
                    is_bg[y][x] = True
                    q.append((x, y))
        for y in range(h):
            for x in (0, w - 1):
                if max(px[x, y][:3]) <= 24 and not is_bg[y][x]:
                    is_bg[y][x] = True
                    q.append((x, y))
        while q:
            cx, cy = q.popleft()
            for nx, ny in ((cx - 1, cy), (cx + 1, cy), (cx, cy - 1), (cx, cy + 1)):
                if 0 <= nx < w and 0 <= ny < h and not is_bg[ny][nx]:
                    if max(px[nx, ny][:3]) <= 26:
                        is_bg[ny][nx] = True
                        q.append((nx, ny))
        for y in range(h):
            for x in range(w):
                if is_bg[y][x]:
                    px[x, y] = (0, 0, 0, 0)
    else:
        for y in range(h):
            for x in range(w):
                r, g, b, a = px[x, y]
                if a <= 3:
                    px[x, y] = (0, 0, 0, 0)

    regions = [
        ("seal_intact", (35, 115, 298, 370), 0.28),
        ("seal_cracked", (298, 115, 548, 370), 0.28),
        ("seal_shattered", (550, 115, 798, 370), 0.28),
        ("chain_cap_left", (805, 115, 1048, 370), 0.28),
        ("chain_cap_right", (1065, 115, 1305, 370), 0.28),
        ("chain_connector", (45, 420, 290, 670), 0.28),
        ("coin_idle", (320, 420, 535, 670), 0.26),
        ("coin_glint", (550, 420, 795, 670), 0.26),
        ("filigree_divider", (810, 480, 1300, 580), 0.65),
    ]

    crops: list[tuple[str, Image.Image, float, float]] = []
    for name, box, scale in regions:
        sub = im.crop(box)
        spx = sub.load()
        sw, sh = sub.size
        xs = [x for y in range(sh) for x in range(sw) if spx[x, y][3] >= 4]
        ys = [y for y in range(sh) for x in range(sw) if spx[x, y][3] >= 4]
        tx0, ty0, tx1, ty1 = min(xs), min(ys), max(xs) + 1, max(ys) + 1
        sxs = [x for y in range(ty0, ty1) for x in range(tx0, tx1) if spx[x, y][3] >= 200]
        sys_ = [y for y in range(ty0, ty1) for x in range(tx0, tx1) if spx[x, y][3] >= 200]
        core_cx = ((min(sxs) + max(sxs)) * 0.5 - tx0) * scale
        core_cy = ((min(sys_) + max(sys_)) * 0.5 - ty0) * scale
        trimmed = sub.crop((tx0, ty0, tx1, ty1))
        nw = max(1, int(round(trimmed.width * scale)))
        nh = max(1, int(round(trimmed.height * scale)))
        rs = trimmed.resize((nw, nh), Image.Resampling.LANCZOS)
        crops.append((name, rs, core_cx, core_cy))

    pad = 4
    row0 = crops[:5]
    row1 = crops[5:]
    r0_w = sum(c[1].width for c in row0) + pad * (len(row0) + 1)
    r0_h = max(c[1].height for c in row0)
    r1_w = sum(c[1].width for c in row1) + pad * (len(row1) + 1)
    r1_h = max(c[1].height for c in row1)

    atlas_w = max(r0_w, r1_w)
    atlas_h = pad + r0_h + pad + r1_h + pad
    sheet = Image.new("RGBA", (atlas_w, atlas_h), (0, 0, 0, 0))

    rects: list[tuple[str, int, int, int, int, float, float]] = []
    cx = pad
    cy = pad
    for name, img, core_cx, core_cy in row0:
        sheet.paste(img, (cx, cy), img)
        rects.append((name, cx, cy, img.width, img.height, core_cx, core_cy))
        cx += img.width + pad

    cx = pad
    cy = pad + r0_h + pad
    for name, img, core_cx, core_cy in row1:
        sheet.paste(img, (cx, cy), img)
        rects.append((name, cx, cy, img.width, img.height, core_cx, core_cy))
        cx += img.width + pad

    sheet.save(OUT / "hud_iron_seals.png")
    print(f"hud_iron_seals.png: {atlas_w}x{atlas_h}")
    for name, x, y, rw, rh, ccx, ccy in rects:
        print(f"  {name:18s}: {{{x}.0f, {y}.0f, {rw}.0f, {rh}.0f}}  core_center=({ccx:.1f}, {ccy:.1f})")


def make_hud_skull() -> None:
    skull_raw = Image.open(RAW / "hud_skull_crucible_raw.png").convert("RGBA")
    sw, sh = skull_raw.size
    spx = skull_raw.load()
    for y in range(585, sh):
        for x in range(sw):
            spx[x, y] = (0, 0, 0, 0)

    slices = [(0, 284), (284, 546), (546, 808), (808, 1068), (1068, sw)]
    scale = 0.32
    pad_l = 20
    pad_t = 32
    raw_cell_w = 276
    raw_cell_h = 448
    cell_w = int(round(raw_cell_w * scale))
    cell_h = int(round(raw_cell_h * scale))
    strip = Image.new("RGBA", (cell_w * len(slices), cell_h), (0, 0, 0, 0))

    for idx, (sx0, sx1) in enumerate(slices):
        bxs = [x for y in range(320, 410) for x in range(sx0, sx1) if spx[x, y][3] >= 200]
        cys = [y for y in range(585) for x in range(sx0, sx1) if spx[x, y][3] >= 200]
        x_ref = max(bxs) - 234
        y_ref = min(cys)
        crop_x0 = x_ref - pad_l
        crop_y0 = y_ref - pad_t
        frame = Image.new("RGBA", (raw_cell_w, raw_cell_h), (0, 0, 0, 0))
        src_x0 = max(sx0, crop_x0)
        src_y0 = max(0, crop_y0)
        src_x1 = min(sx1, crop_x0 + raw_cell_w)
        src_y1 = min(585, crop_y0 + raw_cell_h)
        part = skull_raw.crop((src_x0, src_y0, src_x1, src_y1))
        frame.paste(part, (src_x0 - crop_x0, src_y0 - crop_y0), part)
        resized = frame.resize((cell_w, cell_h), Image.Resampling.LANCZOS)
        strip.paste(resized, (idx * cell_w, 0), resized)

    strip.save(OUT / "hud_skull_crucible.png")
    print(f"hud_skull_crucible.png: {strip.width}x{strip.height} (5x {cell_w}x{cell_h})")

    vfx_raw = Image.open(RAW / "hud_skull_vfx_raw.png").convert("RGBA")
    vw, vh = vfx_raw.size
    vpx = vfx_raw.load()
    for y in range(585, vh):
        for x in range(vw):
            vpx[x, y] = (0, 0, 0, 0)

    vfx_specs = [
        ("vfx_ash_mote", (0, 210), 0.34),
        ("vfx_ash_wisp", (210, 628), 0.30),
        ("vfx_chain_surge", (628, 1028), 0.36),
        ("vfx_seal_repair", (1028, vw), 0.38),
    ]
    vfx_crops: list[tuple[str, Image.Image]] = []
    for name, (vx0, vx1), vscale in vfx_specs:
        sub = vfx_raw.crop((vx0, 0, vx1, 585))
        spx2 = sub.load()
        xs = [x for y in range(sub.height) for x in range(sub.width) if spx2[x, y][3] >= 8]
        ys = [y for y in range(sub.height) for x in range(sub.width) if spx2[x, y][3] >= 8]
        trimmed = sub.crop((min(xs), min(ys), max(xs) + 1, max(ys) + 1))
        nw = max(1, int(round(trimmed.width * vscale)))
        nh = max(1, int(round(trimmed.height * vscale)))
        vfx_crops.append((name, trimmed.resize((nw, nh), Image.Resampling.LANCZOS)))

    pad = 4
    out_w = sum(img.width for _, img in vfx_crops) + pad * (len(vfx_crops) + 1)
    out_h = max(img.height for _, img in vfx_crops) + pad * 2
    vfx_sheet = Image.new("RGBA", (out_w, out_h), (0, 0, 0, 0))
    cx = pad
    print(f"hud_skull_vfx.png: {out_w}x{out_h}")
    for name, img in vfx_crops:
        cy = (out_h - img.height) // 2
        vfx_sheet.paste(img, (cx, cy), img)
        print(f"  {name:18s}: {{{cx}.0f, {cy}.0f, {img.width}.0f, {img.height}.0f}}")
        cx += img.width + pad
    vfx_sheet.save(OUT / "hud_skull_vfx.png")


if __name__ == "__main__":
    make_backdrop()
    make_intro_slides()
    make_coins()
    make_cursor()
    make_hud_iron_seals()
    make_hud_skull()
    extract_on_black(
        RAW / "02_title_logo.jpg",
        OUT / "title_logo.png",
        sparkle_box=(1185, 595, 1265, 675),
        target_h=240,
    )
    extract_on_black(
        RAW / "03_splash_emblem.jpg",
        OUT / "splash_emblem.png",
        sparkle_box=(860, 860, 950, 950),
        target_h=360,
        square_size=384,
    )
    make_serif_font()
    print("UI assets built cleanly.")
