# Unwritten — Work Checklist & Roadmap

Created 2026-12-13. Prioritized list of everything needed to take Unwritten from the
current POC to a finished game. Performance work is deliberately absent from P0 and P1:
the budgets were removed on 2026-12-19 (decision D in `docs/requirements.md`).

---

## P0 — Do Now (Foundation & Core Design)

- [ ] **Map the `vimtutor` syllabus (Lessons 1–7) to spells & floors** — Every spell comes strictly from `vimtutor` (locked in `docs/requirements.md`).
- [ ] **Decide the visual look (3-step art test)** — (1) Pick 2–3 reference games (dark pixel art vs. pre-rendered 3D vs. hand-painted 2D), (2) lock a 4–5 color palette, (3) build one "beauty room" to prove the look. No performance target attached (decision D in `docs/requirements.md`).
- [ ] **Decide the setting and full game design** — Story of the Nameless Warrior (reincarnated as a child, forgotten knight), world zones, in-world names for Normal/Insert/Visual modes, and the ending.
- [ ] **Decide architecture & understand the codebase** — Agree on module boundaries before adding more code, and walk through how each file works.
- [ ] **Split `src/main.cpp` into clean modules** — Move `Floor`, `Hero`, `Enemy`, `Renderer`, and `Telemetry` out of `main.cpp` into focused files so the code stays clean and easy to read.
- [ ] **Spell-learning loop (Inscriptions)** — Start the child warrior with basic movement (`hjkl`); stepping on an inscription unlocks a new spell (counts `1–9`, `d` strike, `w`/`b` dash, etc.) with a clear unlock moment.
- [ ] **Differentiate Normal / Insert / Visual modes in gameplay** — Give each mode a real in-world name, a distinct mechanic, and unmistakable visual cues (color tint, cursor/aura, bottom mode bar).
- [ ] **Multi-floor transitions + external floor files** — Load floors from files under `assets/floors/` and add doorways so the warrior can move between floors.

## P1 — Next (Playable Vertical Slice)

- [ ] **Combat & health loop** — Warrior HP, enemy attack telegraphs (slow-mo gives you time to react), hit feedback, and death/respawn.
- [ ] **Animations & juice** — Walk, idle, spell-cast, hit-flash, slow-mo vignette, and inscription unlock animations.
- [ ] **Story delivery system** — Readable wall inscriptions, short environmental fragments, and minimal NPC dialogue.
- [ ] **Audio (SDL3 / PipeWire)** — Footsteps, slow-mo hum, spell strike, inscription unlock chime, and dark ambient loop.
- [ ] **Save / load system** — Versioned save format written to a temp file and atomically renamed (per `docs/requirements.md` §5).

## P2 — Later (Postponed / Content & Polish)

- [ ] **Character & art design** *(postponed)* — Decide Open Decision A (pixel art / pre-rendered / hand-painted) and replace placeholder sprites and greybox tiles.
- [ ] **Copy & trim Neovim's Vim parser** *(deferred)* — Evaluate pulling and trimming Neovim's parser to our needs once the full spell list is locked.
- [ ] **Custom Lua spell-crafting** *(very late / post-core)* — Let players write custom Lua configs to craft their own spells (sandboxed so it cannot break core progression).
- [ ] **Build every floor in `docs/floors.md` + 1 ending** — Hand-tune every floor, puzzle, enemy encounter, and the final sequence.
- [ ] **Performance pass** *(only once the game plays end to end)* — Build with `-DUNWRITTEN_PROFILE=ON`, read Tracy against real content, fix the worst thing, measure again. There is no target number until one is measured.
- [ ] **Release & packaging** — Older-glibc Linux container build, Windows build, macOS build + notarization, and Steam / AppImage packaging.
