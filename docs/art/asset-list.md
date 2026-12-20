# Asset List — Floor 1

Written 2026-12-19. The target look is the reference chamber image: an enclosed
stone room, oblique (3/4 top-down) projection, warm torchlight against cold
stone. Style rules stay as `docs/art-brief.md` sets them. This file is the
shopping list only.

## The grid everything is drawn to

Two numbers decide every size below. They change from the current build.

| Thing | Now | Target | Why |
|---|---|---|---|
| Logical resolution | 384x216 | **480x270** | 480x270 x 4 = 1920x1080 exactly, so pixel art stays crisp |
| Tile | 12x16 | **24x24** | 12px has no room for a painted flagstone |
| Visible tiles | 32 x 13 | **20 x 11** | matches the reference's framing |

Floor 1 is currently an 80x9 corridor. It becomes a **20x11 enclosed chamber**
that fits one screen with no scrolling. That change is free and comes first.

All sizes below are in logical pixels, drawn at 1x. The game scales by 4.

## Tier 1 — without these the room cannot be drawn

Thirteen sheets. This alone replaces every coloured rectangle in the game.

| # | Asset | Size | Count | Notes |
|---|---|---|---|---|
| 1 | Floor flagstone | 24x24 | 6 variants | plain, cracked, chipped, mossy, drain, worn. Must tile seamlessly |
| 2 | Floor edge shadow | 24x8 | 1 | dark strip a wall casts onto the floor below it |
| 3 | Wall top | 24x24 | 4 variants | the surface seen from above |
| 4 | Wall front face | 24x24 | 4 variants | the vertical side facing the camera. Courses of block, as in the reference |
| 5 | Wall face base | 24x8 | 1 | dirt and rubble line where wall meets floor |
| 6 | Wall lit rim | 24x4 | 1 | bright top edge that catches light |
| 7 | Wall corner, inner + outer | 24x24 | 4 | so corners do not read as a seam |
| 8 | Water | 24x24 | 4 frames | animated loop |
| 9 | Pit, top edge / body / bottom edge | 24x24 | 3 | the `^` tile |
| 10 | Inscription slab | 24x24 | 1 + 3 glow frames | the readable tile |
| 11 | Pressure plate | 24x24 | 2 states | up, pressed |
| 12 | Gate | 24x24 | 2 states | closed bars, open |
| 13 | Exit doorway arch | 72x96 | 2 states | the big runed arch. Spans 3 tiles wide, 4 tall |

## Tier 2 — the props that make it look like the reference

The reference image is 70% props. Without these the room is an empty box, whatever
the tiles look like.

| # | Asset | Size | Count | Notes |
|---|---|---|---|---|
| 14 | **Monolith on stepped plinth** | 48x80 | 1 | the blank standing stone. The game is called Unwritten; this is its centrepiece. Surface stays blank |
| 15 | Pillar, standing | 24x72 | 2 | |
| 16 | Pillar, broken | 24x40 | 2 | |
| 17 | Pillar, fallen | 48x24 | 2 | lying on the floor |
| 18 | Sarcophagus | 48x32 | 2 | lid on, lid askew |
| 19 | Grave marker / headstone | 24x32 | 2 | |
| 20 | Gargoyle statue | 24x32 | 2 poses | sits against the wall |
| 21 | Wall torch bracket | 8x16 | 1 + 4 flame frames | |
| 22 | Floor brazier on tripod | 24x32 | 1 + 4 flame frames | the big fire bowls |
| 23 | Barred wall alcove / window | 24x32 | 2 | |
| 24 | Rubble, small | 16x16 | 3 | |
| 25 | Rubble, large | 32x24 | 2 | |
| 26 | Loose stone block | 24x16 | 2 | |
| 27 | Moss and grass tuft | 8x8 | 4 | scattered in floor cracks |

## Tier 3 — light and feel

Light is currently one flat brightness per tile. That is why the lighting looks
like squares. These fix it.

| # | Asset | Size | Count | Notes |
|---|---|---|---|---|
| 28 | Soft radial light | 128x128 | 1 | white, transparent edge, drawn additively. The single biggest fix to the square banding |
| 29 | Torch glow | 64x64 | 1 | warm, additive |
| 30 | Hero lantern glow | 96x96 | 1 | |
| 31 | Dust mote | 8x8 | 3 | drifting specks in the light |
| 32 | Rune glow decal | 24x24 | 2 | |

## Tier 4 — character and interface

| # | Asset | Size | Count | Notes |
|---|---|---|---|---|
| 33 | The Nameless, walk sheet | 16x32 per cell | 4 facings x 4 frames | redraw of the existing hero at the new tile size |
| 34 | The Nameless, idle | 16x32 per cell | 2 frames | breathing |
| 35 | Motion grid cell | 24x24 | 1 | thin cyan outline, the overlay around the hero |
| 36 | Motion preview arrow | 24x24 | 2 | shaft segment, head. Draws the `4w` path |
| 37 | Target marker bracket | 24x24 | 1 | the box on the destination tile |
| 38 | Spell box frame | 180x48 | 1 | nine-slice. Holds `-- NORMAL --` and the pending keys |
| 39 | Minimap frame | 140x90 | 1 | nine-slice, top right |
| 40 | Minimap room blob | 16x16 | 3 | visited, current, unvisited |
| 41 | Bitmap font | 8x8 per glyph | ASCII 32-126 | there is no font in the game at all right now |

## Totals

| Tier | Sheets | Individual images |
|---|---|---|
| 1 Tiles | 13 | 38 |
| 2 Props | 14 | 32 |
| 3 Light | 5 | 8 |
| 4 Hero and UI | 9 | 40 |
| **All** | **41** | **118** |

## Order of work

1. Change the resolution to 480x270 and the tile to 24x24. Code only.
2. Rebuild floor-01 as a 20x11 chamber. One text file.
3. Tier 1 lands. The room is drawn from art, not rectangles.
4. Tier 3 lands. The lighting stops being square.
5. Tier 2 lands. The room stops being empty.
6. Tier 4 lands. The hero and the spell box match the reference.

Steps 1 and 2 need no art and can be done now.
