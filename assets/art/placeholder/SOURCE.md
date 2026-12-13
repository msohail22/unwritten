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
