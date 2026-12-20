# Art Style Brief — Unwritten

Written 2026-12-14, using the `art:style-brief` command from the
`gamedev-claude-plugins` marketplace. This is the reference for every art
decision. Numbers and palettes live in `docs/requirements.md` §3b; this file is
the *why*.

## Visual identity in one sentence

A cold, unlit ruin rendered in flat shapes, where warm light exists only where
the Black Brand is carved — including on the player who can read it.

## Style keywords

Cold. Flat. Sparse. Legible. Lamp-lit.

## The rule that makes this a style

**Warm means language.** Cream is not the highlight colour or the UI colour. It
is what the Black Brand looks like. An inscription glows cream. A learned
motion flashes cream. The Nameless is warm because he can read; the wraiths are
cold because they cannot.

| Role | Colour | Meaning |
|---|---|---|
| Dominant | `#0f2a3f` | the dead kingdom — floor, walls, 80% of every screen |
| Neutral | `#4e495f` `#816271` | stone that survived — pillars, doors |
| Accent | `#f6d6bd` | the Black Brand, and only the Black Brand |
| Hero | `#c3a38a` | the player, because he carries the Black Brand |
| Threat | `#997577` | damage and enemy tells — never full red |

## Shape language

| | Shape | Why |
|---|---|---|
| Hero | upright, narrow, vertical | the only deliberate vertical silhouette; reads as intent |
| Enemies | wide, hunched, asymmetric | horizontal masses that never stand straight |
| Environment | hard rectangles, no curves | `3l` means three tiles right; a curve lies about where a tile ends |
| The Black Brand | thin glowing strokes | the only thing that is neither block nor creature |

The environment rule comes from the game, not from taste. **The grid is UI
pretending to be a floor.**

## Reference touchstones

| Reference | Take only this |
|---|---|
| Darkest Dungeon | light as a resource; you see only what is lit |
| Hyper Light Drifter | flat colour, zero texture, carried by silhouette and palette |
| Diablo (1996) | the mood of a dead place; no decoration for its own sake |
| Vim's status line | the pending-command readout is diegetic — the spell being spoken |

## What we are NOT

- **Not retro nostalgia.** No scanlines, no dithering, no fake 8-bit limits. The
  low resolution is a production-cost decision, not an aesthetic one.
- **Not Hollow Knight's density.** Take its exploration, not its hand-inked
  parallax foliage. That is years of art.
- **Not texture.** No noise, no grain, no stone speckle. Flat fills plus one
  light direction.
- **Not red for danger.** Full-saturation red breaks the palette and fails
  colourblind players. Threat reads as shape and motion.

## Decisions taken 2026-12-14

| # | Question | Choice | Reason |
|---|---|---|---|
| 1 | How does the hero show he can read the Black Brand? | **The Black Brand glows on his skin** — cream marks on chest and forearms | Ties the art to the teaching. The marks can brighten as motions are learned, so his body becomes the progress bar. Cheap: one sprite plus a glow layer. |
| 2 | What makes 30 floors feel different with 8 colours? | **Light placement** — same palette and tiles everywhere; each floor's vignette has its own centre, shape and strength | Nearly free, and the vignette already exists. A long dim corridor and a bright round chamber share every asset. |
| 3 | What to build first from this brief? | **The hero** | He was the only thing failing the beauty-room test. |

Rejected for #2, recorded so it is not re-proposed: **zone palettes** (swapping
one or two of the 8 colours per zone). Real variety, but every swap has to be
re-checked against the brightness rule, and there is no budget for that at this
scale. Revisit only if light placement proves too samey past floor 15.

## First art test

One image: **the hero standing near an inscription tile in a dark floor, with a
wraith two tiles away.** It proves the whole style at once — cream Script, warm
hero, cold world, cold enemy, vignette falloff, four distinct silhouettes in
greyscale.

Status 2026-12-14: **passes.** Both the hero and the wraith are findable with
the colour removed, checked against the `F1` greyscale view.

## Production

- **Complexity:** low, deliberately. Flat fills, one light direction, 8 colours.
- **Team:** solo.
- **Key challenge:** not drawing — **restraint.** Every floor is the same 8
  colours and the same rectangles. The discipline is making 30 floors feel
  different through layout and light, never through new assets.
