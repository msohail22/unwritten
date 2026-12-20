# Unwritten — Floor Design

Decided 2026-12-19. This file is the floor-by-floor plan. It is downstream of
`docs/requirements.md` §3c, which is the authority on what spells exist. If a
spell appears here that is not in §3c, this file is wrong.

---

## 1. The four decisions this file rests on

Decided 2026-12-19.

| Decision | Choice | Consequence |
|---|---|---|
| Floor scale | **Multi-screen floor, camera follows** | A floor is 3–4 screens wide. Long motions (`10l`, `G`, `/`) pay off because distance is real. The cost: the whole puzzle is never on screen, so each floor must be legible one screen at a time. |
| Teaching | **The inscription shows the keys literally** | A wall plaque reads the command. Nobody gets stuck on an unguessable spell like `ciw`. Matches `vimtutor`. |
| Failure | **Die and respawn at floor entry** | Every floor has stakes. Respawn is instant and at the floor's mouth, never further back. No lost progress, no resource loss. |
| Unlock order | **Strictly linear** | Spell N+1 requires spell N. One authored sequence. `d` is guaranteed before `diw`; `v` before `"ayiw`. |

### What "multi-screen floor" means in tiles

```
one floor, 3 screens wide

screen 1          screen 2          screen 3
+---------------+ +---------------+ +---------------+
| entry         | | the gate      | | the inscription|
| respawn point | | (needs the    | | and the exit  |
| safe          | |  new spell)   | |               |
+---------------+ +---------------+ +---------------+
 ^                                                ^
 |-------------- camera follows the hero ---------|

40 x 22 tiles per screen at 640x360, 16x16 tiles.
A 3-screen floor is 120 x 22 tiles.
```

The pattern inside every floor is the same three beats:

1. **Screen 1 — safe.** The inscription is here. Read it, nothing can hurt you.
2. **Screen 2 — the gate.** The new spell is the only way through. One enemy or
   one obstacle, and the slow answer fails.
3. **Screen 3 — the drill.** Three more uses of the new spell, mixed with old
   spells, then the exit.

Beat 3 is where the reuse budget lives: **1 new spell + 3 old ones per floor.**

---

## 2. The campaign at a glance

26 floors as a first pass. 23 floors, 3 boss arenas.

**The floor count is not a budget.** It was capped at 25–35 until 2026-12-19
(decision C in `docs/requirements.md`). It is now an output: a spell gets the
floors it needs to be taught well, and the total is whatever that adds up to. If
`diw` turns out to need three floors, it gets three.

```
ZONE 1  The Sunken Archive        floors 1-6    foundations
        BOSS  The Rubric
ZONE 2  The Collapsed Scriptorium floors 7-13   motion and echo
        BOSS  The Palimpsest
ZONE 3  The Throne Approach       floors 14-23  precision
        BOSS  The Hollow Sovereign
        ---------------------------------------------------
        THE UNWRITTEN DEPTHS      endless      all 29 spells
```

Teaching stops at floor 23. Everything after it is practice.

---

## 3. The floors

Each row: the spells introduced, the gate that forces them, and the old spells
the drill screen reuses.

### Zone 1 — The Sunken Archive

**Floor 1 — The Waking Floor.** `h` `j` `k` `l`
- Gate: nothing. There is no enemy in the first floor.
- Shape: a long flooded corridor. The only way out is to walk it.
- Inscription: `h j k l — STEP. Left. Down. Up. Right.`
- Reuse: none. This is the first floor.

**Floor 2 — The Counting Stair.** `1`–`9` counts
- Gate: a collapsing bridge. It holds for one press, not four. `4l` crosses it;
  `l l l l` drops you.
- Inscription: `[count] — AMPLIFY. A number before a motion repeats it.`
- Reuse: `hjkl`.
- This is the first floor where the slow answer kills you, and it is deliberately
  second. The player learns early that efficiency is survival.

**Floor 3 — The Censor.** `x`
- Gate: a rune blocking a doorway. `x` deletes the tile under you.
- Enemy: **Censor** — a crawling blot. One tile, dies to one `x`.
- Inscription: `x — STRIKE. Unmake the tile beneath you.`
- Reuse: `hjkl`, counts.

**Floor 4 — The Scriptorium Cell.** `i` `a` `A`
- Gate: a sealed door with an empty rune slot. Enter Scribe, write the rune,
  leave Scribe. `A` is forced by a slot at the far edge of a line.
- Inscription: `i — SCRIBE before. a — SCRIBE after. A — SCRIBE at the edge.`
- Reuse: `x`, counts, `hjkl`.

**Floor 5 — The Tide.** `u` `<C-r>`
- Gate: the floor is a puzzle you can break. The exit needs a wall you just
  destroyed, so you must `u` it back.
- Inscription: `u — REWIND. <C-r> — REWIND FORWARD.`
- Reuse: `x`, `i`, counts.
- Rewind is taught fifth, before anything hard, because every later floor assumes
  the player can undo a mistake instead of dying for it.

**Floor 6 — The Severing Gallery.** `d` + motion, `dd`
- Gate: a wall of runes too wide for `x`. `dd` takes the row.
- Enemy: **Warden** — three tiles wide, armoured. `x` does nothing. `d` + a
  motion kills it.
- Inscription: `d{motion} — SEVER along a path. dd — SEVER a whole row.`
- Reuse: `u`, counts, `x`, `hjkl`.

**BOSS — The Rubric.** Arena. Requires `x`, `d`+motion, `dd`, counts, `u`.
- Teaches nothing. Tests the five spells of Zone 1.

### Zone 2 — The Collapsed Scriptorium

**Floor 7 — The Leap.** `w` `b` `e`
- Gate: a gap between word-blocks. `hjkl` cannot cross it; `w` lands on the next
  block.
- Enemy: **Skipper** — moves only on word boundaries. You must meet it there.
- Inscription: `w — LEAP forward a word. b — LEAP back. e — LEAP to the end.`
- Reuse: `d`+motion (so `dw` is discovered, not taught), counts, `u`.

**Floor 8 — The Edge.** `0` `$`
- Gate: a 3-screen-wide floor with a switch at each end and a timer between them.
  Only `0` and `$` are fast enough.
- Inscription: `0 — EDGE DASH to the start. $ — EDGE DASH to the end.`
- Reuse: `w`, `b`, counts, `d`+motion.

**Floor 9 — The Ascent.** `gg` `G` `{count}G`
- Gate: a vertical shaft. `G` drops to the bottom, `gg` returns to the top,
  `12G` stops at a specific ledge.
- Inscription: `gg — ASCEND to the first row. G — DESCEND to the last. {count}G — to a row.`
- Reuse: `$`, `0`, `w`, counts.

**Floor 10 — The Echo.** `y` `yw` `yy`, `p` `P`
- Gate: a bridge with a missing span. Copy a span that exists, put it in the gap.
- Enemy: **Mirror** — reflects your last cast. The only way past is to yank its
  pattern and put it back.
- Inscription: `y{motion} — YANK a pattern. yy — YANK a row. p / P — PUT it after / before.`
- Reuse: `dd` (its echo is already in the register), `G`, `w`, counts.

**Floor 11 — The Overwrite.** `r` `R`
- Gate: a rune sequence that must be corrected in place, not deleted. `x` then
  `i` breaks the length; `r` keeps it.
- Inscription: `r{char} — OVERWRITE one tile. R — OVERWRITE, held.`
- Reuse: `p`, `y`, `$`, `u`.

**Floor 12 — The Changing Floor.** `c` `ce` `c$`
- Gate: a timed rune. Sever-then-scribe as two casts is too slow; `ce` is one.
- Enemy: **Warden, armoured** — a Warden that re-forms unless the kill and the
  rewrite happen in one cast.
- Inscription: `c{motion} — SEVER, then SCRIBE, in one cast.`
- Reuse: `d`+motion, `e`, `$`, `r`, `u`.

**Floor 13 — The Sight.** `v`
- Gate: a swarm of single tiles. One `x` each is too slow. `v` a box, then `d`.
- Enemy: **Glyph Swarm** — six tiles, each harmless, together lethal. Only a
  visual selection clears them in time.
- Inscription: `v — SIGHT. Expand with a motion, then cast an operator.`
- Reuse: `w`, `$`, `y`, `d`, counts.

**BOSS — The Palimpsest.** Arena. Requires `w b e 0 $`, `y p`, `c`, `v`, `G`.

### Zone 3 — The Throne Approach

**Floor 14 — The Seeking Dark.** `/` `?` `n` `N`
- Gate: the floor is unlit. The exit rune is named on the inscription; `/` finds
  it. `n` walks the other matches.
- Inscription: `/{name} — SEEK forward. ?{name} — SEEK back. n / N — the next / previous.`
- Reuse: `G`, `gg`, `v`, `d`+motion.

**Floor 15 — The Retrace.** `<C-o>` `<C-i>` `%`
- Gate: two sealed gates on opposite screens, matched by a pair rune. `%` jumps
  between them; `<C-o>` walks back the jumps you made getting here.
- Inscription: `% — PAIR. <C-o> / <C-i> — RETRACE back / forward.`
- Reuse: `/`, `n`, `G`, counts.

**Floor 16 — The New Row.** `o` `O`
- Gate: a chasm with no bridge. `o` writes a new row beneath you to stand on.
- Inscription: `o — SCRIBE a new row below. O — above.`
- Reuse: `i`, `A`, `p`, `u`, `%`.

**Floor 17 — The Grasp.** `iw` `aw`
- Gate: a rune embedded in a word-block. `dw` takes too much and breaks the
  block; `diw` takes exactly the rune.
- Enemy: **Parasite** — lives inside a word-block that must survive. Killing the
  block kills you. `diw` extracts it.
- Inscription: `diw — SEVER inside a word. daw — SEVER a word and its space.`
- Reuse: `d`, `c`, `y`, `w`, `v`.
- This is the first floor that teaches a *shape*, not a destination, and it is the
  hinge of the whole game. Every operator the player already has gains a new
  object here: `ciw`, `yiw`, `viw` are discovered, never taught.

**Floor 18 — The Nested Gates.** `i(` `a(` `i[` `a[` `i{` `a{` `i<` `a<` `i"` `a"`
- Gate: gates inside gates. The inner contents must be taken without breaking the
  bracket runes.
- Inscription: `di( — SEVER inside the pair. da( — SEVER the pair as well.`
- Reuse: `%`, `iw`, `c`, `v`, `/`.

**Floor 19 — The Deeper Grasp.** `it` `at` `ip` `ap` `is` `as`
- Gate: a tagged reliquary, a paragraph-block floor, a sentence-chain lock.
- Inscription: `dit dip dis — SEVER inside a tag, a block, a sentence.`
- Reuse: `i(`, `iw`, `y`, `p`, `v`.

**Floor 20 — The Vessels.** `"a`–`"z`, `<C-r>a`
- Gate: three doors needing three different patterns, held at once. One register
  cannot do it.
- Enemy: **Hoarder** — overwrites the unnamed register every time it moves, so
  only a named Vessel survives the trip.
- Inscription: `"ayiw — YANK into Vessel a. "ap — POUR Vessel a. <C-r>a — POUR while scribing.`
- Reuse: `y`, `p`, `iw`, `i(`, `v`.

**Floor 21 — The Unmaking.** `"_`
- Gate: a rune that must be destroyed with no echo. Any ordinary sever leaves a
  copy, and the copy re-forms the enemy.
- Enemy: **Revenant** — rebuilds itself from whatever is in the unnamed register.
- Inscription: `"_d{motion} — UNMAKE. Destroy with no echo.`
- Reuse: `"a`, `d`, `iw`, `p`, `u`.

**Floor 22 — The Anchor.** `ma` `'a` `` `a `` `d'a`
- Gate: a floor that reconfigures behind you. You must mark the way back before it
  changes, then leap to the mark.
- Inscription: `ma — ANCHOR here. 'a — LEAP to the anchor. d'a — SEVER to it.`
- Reuse: `<C-o>`, `/`, `G`, `"a`, `v`.

**Floor 23 — The Rewriting.** `:s/old/new/` and its `g` `c` `%` `#,#` forms
- Gate: the world itself is written wrong. Every instance of one rune must become
  another, across the whole floor. No per-tile spell is fast enough.
- Inscription: `:s/old/new/g — REWRITE. :%s/old/new/g — REWRITE the world.`
- Reuse: everything. This is the last teaching floor.

**BOSS — The Hollow Sovereign.** Arena. Requires every spell. Final phase is a
`:%s` on the boss's own name.

---

## 4. The enemy requirement table

Every enemy declares, as data, which spell kills it and what that costs in
keypresses. The infinite dungeon is generated by filtering this table against the
player's unlocked set. No enemy is hand-placed below floor 23.

| Enemy | Requires | Presses | First seen |
|---|---|---|---|
| Censor | `x` | 1 | floor 3 |
| Warden | `d` + motion | 2 | floor 6 |
| Skipper | `dw` or `db` | 2 | floor 7 |
| Mirror | `yy` then `p` | 3 | floor 10 |
| Warden, armoured | `ce` + text | 3+ | floor 12 |
| Glyph Swarm | `v` + motion + `d` | 4 | floor 13 |
| Parasite | `diw` | 3 | floor 17 |
| Bracketed Host | `di(` or `da(` | 3 | floor 18 |
| Reliquary | `dit` | 3 | floor 19 |
| Hoarder | `"ayiw` then `"ap` | 7 | floor 20 |
| Revenant | `"_d` + motion | 4 | floor 21 |
| Shifting Floor | `ma` then `'a` | 4 | floor 22 |

**Press cost is the balance dial.** A floor of the dungeon is a press budget. A
player who solves it with `hjkl` runs out; a player who uses the right spell has
presses to spare. This is the mechanism that stops the dungeon degenerating into
walking, and it is the same pressure Vim applies in real life.

---

## 5. The spell usage check

The design rule is **no spell goes unused for more than 3 floors.** Because the
floors are authored, this is checkable: a script reads the floor definitions, and
prints the gap for every spell in `docs/requirements.md` §3c. A spell with a gap
of 11 is a spell the player has forgotten.

```
SPELL USAGE across 23 floors

hjkl   #######################  every floor
count  ..#####################  from floor 2
x      ..#####################  from floor 3
u      ....###################  from floor 5
d      .....##################  from floor 6
w b e  ......#################  from floor 7
y p    .........##############  from floor 10
v      ............###########  from floor 13
iw     ................#######  from floor 17
"a     ...................####  from floor 20
:s     ......................#  taught last, practised only in the Depths
```

The last two rows are the known weakness: the spells taught in Zone 3 get little
campaign practice. The Depths cover it. Now that the floor count is uncapped,
adding floors is also allowed as a fix — but it is the second choice, because a
spell taught late and drilled in the Depths is better than a spell taught early
in a floor with no reason to exist.

---

## 6. What is not decided yet

- The press budget per dungeon floor, and how it scales with depth. Needs
  playtesting, not a guess.
- Whether the Depths generate floors from the same 3-screen template or a
  different one.
- The inscription text is placeholder. It states the keys correctly; the voice
  is not written.
- Zone 2 and Zone 3 enemies have no art. See `docs/art-brief.md`.
