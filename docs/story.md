# Unwritten — Story, World & Combat Design

Decided 2026-12-13. Scope target: 3 zones, 3 bosses, 1 ending. The floor count is
uncapped as of 2026-12-19 (decision C in `docs/requirements.md`). The floor-by-floor
plan lives in `docs/floors.md`, which is the authority on floors; the zone fiction
below is the authority on why they exist.

**Updated 2026-12-19.** The spell list is no longer "~12 spells". It is the whole
`vimtutor` syllabus, both chapters, listed command by command in
`docs/requirements.md` §3c. The zone breakdown below is the Chapter 1 version and
is now a draft: the new spells (text objects, registers, marks) have no zone, no
enemy and no inscription yet. Assigning them is open work, and §3c is the
authority on what exists, not this file.

---

## 1. Premise & Twist

You play **The Nameless Warrior** — a child who wakes at the bottom of a ruined kingdom
with no name and no memory.

- **The Twist:** In your past life you were the kingdom's greatest knight. You were not
  killed — you **erased your own name** (`dd`'d yourself out of the world's Book) to seal
  an ancient tyrant. Decades later, you wake as a nameless child. Your mind forgot your
  name, but your hands still remember **The Black Brand** (Vim muscle memory).
- **The Goal:** Climb upward from the **Sunken Archive** through 3 zones to reach the
  **Throne of the Unwritten**, where the tyrant still sits.
- **Storytelling:** 80% environmental — short 2–3 line wall inscriptions + 3–4 quiet NPCs
  (*Hollow Knight* / *Dark Souls* style). No long cutscenes.

---

## 2. The Three Modes

Each mode has an in-world name, a distinct visual cue, and a real mechanic:

| Vim Mode | In-World Name | Visual Cue | Mechanic |
|---|---|---|---|
| **Normal** | **Stance** | Default dim torchlight | Move (`hjkl`), amplify (`1–9`), leap (`w`/`b`), strike (`d` + motion). Pending command triggers **20% slow-mo**. |
| **Visual** | **Sight** | Violet aura + highlighted tile box | Press `v`, expand a zone with `hjkl`, then cast an operator (`d` = shatter all enemies/crates in the box, `y` = copy a rune pattern). |
| **Insert** | **Scribe** | Warm gold glow + cursor rune on floor | Stop moving and write a rune onto the floor or a shrine (place a protective Ward, or inscribe a word to unseal a door). |

---

## 3. Zones, Spells, Enemies & Bosses (Draft)

Every enemy and boss is designed to **teach and test** the spells unlocked in that zone.

### Zone 1: The Sunken Archive (floors 1–6 in `docs/floors.md`)
*Damp stone vaults, crumbling bookshelves, glowing floor runes.*

- **Spells unlocked:**
  1. `h j k l` — **Step** (starting ability)
  2. `1–9` — **Amplify** (repeat motion/strike, triggers slow-mo)
  3. `d` + motion — **Sever** (melee/blade strike in a direction)
- **Enemies:**
  - **Ink Hound** — Patrols straight rows/columns. Teaches `3l` dodging and `dl` timing.
  - **Censor** — Shielded front, vulnerable from the side/back. Teaches stepping around with counts.
- **Boss 1 — The Archivist:** Sweeps slow ink beams across rows and columns. Forces you to use counts (`4j`, `3l`) in slow-mo to reach safe tiles and strike (`d`).

### Zone 2: The Fractured Scriptorium (floors 7–13 in `docs/floors.md`)
*Broken stone bridges, etched pillars, floating slabs over a dark chasm.*

- **Spells unlocked:**
  4. `w` / `b` — **Leap** (jump to the next/previous pillar, rune, or enemy)
  5. `0` / `$` — **Edge Dash** (snap to the far left/right wall of the floor)
  6. `v` — **Sight** (Visual mode: mark a rectangular zone + `d` to shatter clusters)
- **Enemies:**
  - **Line Warden** — Fires slow bolts down entire rows. Teaches `w`/`b` leaping and `0`/`$` edge dashes.
  - **Glyph Swarm** — Clusters of fragile floating runes. Teaches `v` Sight + `d` area shatter.
- **Boss 2 — The Redactor:** Erases floor tiles to split the arena and summons Glyph Swarms. Tests `w`/`b` leaps across gaps + `v` Sight shatters.

### Zone 3: The Spire of the Unwritten (floors 14–23 in `docs/floors.md`)
*A ruined cathedral climbing into ash and dark sky.*

- **Spells unlocked:**
  7. `i` — **Scribe** (Insert mode: place a Ward barrier on a tile or unseal a shrine)
  8. `y` / `p` — **Echo** (Yank a rune or enemy projectile pattern, Put it back at them)
  9. `u` — **Rewind** (Undo: snap back to your previous tile to escape lethal traps)
- **Enemies:**
  - **Hollow Knight Echo** — Fast sentinel that mirrors your last motion. Teaches `u` Rewind and `i` Ward placement.
- **Final Boss — The Hollow Sovereign:** The tyrant you sealed away, wearing the echo of your old knight's armor. Tests every spell you learned; the final blow is inscribing and severing his name.
