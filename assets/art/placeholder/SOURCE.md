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
