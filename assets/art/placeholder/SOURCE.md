# Placeholder character art

**This is temporary.** It stands in until The Nameless is drawn. Nothing about the
game's look should be decided from it.

| | |
|---|---|
| Name | Platforming Character |
| Source | https://opengameart.org/content/platforming-character |
| File downloaded | `moikmellah_recolor_2.png`, 2026-12-13 |
| Licence | CC0 1.0 Universal (public domain) |
| Attribution | Not legally required. The uploader asks for credit to themselves and to MoikMellah, whose base model it is built on. |

## What changed

The download had a solid magenta background, `#e56ad1`, not transparency. That colour
was keyed out to alpha and the result saved as `hero_sheet.png`. Nothing else was edited.

## Sheet layout

Frames are **32 x 64**, in a 10-wide grid. 55 frames in total.

```
row 0  10 frames   idle, then the start of a jump
row 1  10 frames   walk / run
row 2  10 frames   punch
row 3  10 frames   kick
row 4  10 frames   kick, continued
row 5   5 frames   death
```

Row contents were read off the rendered sheet by eye, not from the source page. Confirm a
row before you wire it to an animation.

`preview.png` is rows 0-4 at 3x on a dark field. It is for looking at, not for loading.

---

## Isometric hero (`iso_hero_sheet.png`)

**Temporary placeholder** for isometric movement prototyping.

| | |
|---|---|
| Name | Isometric Hero and Heroine (FLARE) |
| Author | Clint Bellanger |
| Source | https://opengameart.org/content/isometric-hero-and-heroine |
| File downloaded | `isometric_hero.zip`, 2026-12-13 |
| Layers composited | `steel_armor.png` + `male_head1.png` + `longsword.png` (8-bit RGBA PNG32) |
| Licence | CC-BY 3.0 / CC-BY-SA 3.0 (attribution required: Clint Bellanger) |

### Sheet layout

Frames are **128 x 128**, in a **32-wide x 8-tall** grid (`4096 x 1024`).

- 8 rows = 8 isometric directions (W, NW, N, NE, E, SE, S, SW)
- Columns 0–3: stance / idle
- Columns 4–11: run / walk
- Columns 12–15: melee swing

---

## Enemy wraith (`PLACEHOLDER_enemy_wraith.png`)

**Temporary placeholder.** The filename shouts PLACEHOLDER on purpose, so it is never
mistaken for this game's own art. It is a stand-in for the patrol enemy only.

| | |
|---|---|
| Name | Tiny Dungeon (1.0) |
| Author | Kenney — www.kenney.nl |
| Source | https://opengameart.org/content/tiny-dungeon |
| File downloaded | `kenney_tinydungeon.zip`, 98530 bytes, 2026-12-14 |
| Licence | CC0 1.0 Universal (public domain), per `License.txt` in the zip, kept beside the sprite as `PLACEHOLDER_enemy_wraith.LICENSE.txt` |
| Attribution | Not required. Kenney asks for credit but does not demand it. |

### What was taken

One 16x16 tile, cut from `Tilemap/tilemap_packed.png` (192x176, a 12x11 grid of 16x16
tiles) at grid position **column 1, row 10**:

```
magick tilemap_packed.png -crop 16x16+16+160 +repage PLACEHOLDER_enemy_wraith.png
```

Nothing else was edited. No recolour, no rescale. The rest of the pack was not kept.

### Why this tile

It is pale against a dark floor, so it sits in the bright band the brightness rule in
`docs/requirements.md` §3b demands, and its silhouette is not a rectangle, so it
survives the `F1` greyscale check without relying on colour.

It is drawn at **24x24** in the 640x360 logical space, scaled with nearest-neighbour.

---

## The Nameless (`PLACEHOLDER_hero_nameless.png`)

**Temporary, but the first art drawn for this game rather than downloaded.** It is a
placeholder because it is one static frame with no facing and no walk cycle, not because
the design is provisional. The design is in `docs/art-brief.md`.

| | |
|---|---|
| Size | 16 x 20, drawn at 19 x 24 in the 640x360 logical space |
| Palette | Nyx8 only — `#08141e` `#0f2a3f` `#20394f` `#4e495f` `#c3a38a` `#f6d6bd` |
| Author | Mohammed Sohail, 2026-12-14 |
| Licence | This project's own |

Hooded figure, narrow vertical silhouette. The warm tones carry the meaning: `#c3a38a`
on the face and hands, `#f6d6bd` for the First Script burned into the chest and forearms.
He is warm because he can read; nothing else cold in the room can.

### What it replaced

`iso_hero_sheet.png` (Clint Bellanger, CC-BY 3.0) is no longer loaded. It was 128x128
isometric frames for an 8-direction sheet, at the wrong resolution and the wrong palette
for the 2026-12-14 art direction, and it failed the brightness rule: a near-black figure
on a near-black floor. The file is kept in this folder for reference only.

### What is missing

- **No facing.** `hero.facing_row` is computed and ignored. One sprite is drawn whichever
  way he moves.
- **No walk cycle.** The old sheet animated; this does not. The animation budget in
  `docs/requirements.md` §3b is 4 frames x 4 animations, so the sheet this becomes is
  16 cells of 16x20.
