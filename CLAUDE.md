# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Status

The repository is empty: no commits, no `Cargo.toml`, no source. Everything below is the
agreed design, not code that exists. When you add the first crate, update this file with
the real layout and the real commands.

**`docs/requirements.md` is the source of truth for platforms, budgets and scope.** Read it
before proposing any feature. The headlines are repeated here because they constrain every
line of code.

## Hard constraints

Decided 2026-12-13. These are budgets, not hopes. Changing one needs a dated decision in
`docs/requirements.md`, with the reason.

**Platforms: desktop only, forever.** Windows, Linux, macOS. No phone, tablet, web or
console. The input layer may assume a physical keyboard permanently; do not write
abstractions that hedge against a touchscreen.

**Order: Linux first**, Windows second, macOS third. Build order, not a cut. Two Linux
facts that bite early, both measured 2026-12-13 on the dev machine: the session is
**Wayland/Hyprland**, so Bevy's `wayland` feature must be verified against the pinned
version's `Cargo.toml` (getting it wrong silently falls back to XWayland and still
"works"); and the dev machine's **glibc is 2.44**, which is newer than any mainstream
distro, so release builds must be produced in an older-glibc container or they will not
start on users' machines.

**Hardware floor: a 2017 office laptop with no discrete GPU** — Intel i5-7200U, Intel UHD
620, 8 GB RAM, 1920x1080.

| Resource | Our budget |
|---|---|
| Frame time | **8 ms** of the 16.6 ms frame |
| System RAM | **200 MB** peak |
| VRAM | **256 MB** (shared with system memory) |
| Disk installed | **150 MB** |
| Hot-loop allocations | **zero** |

```
one frame, 16.6 ms
|- input + vim parse   0.1 ms   must be imperceptible
|- game simulation     2.0 ms
|- physics (Avian2D)   2.0 ms
|- render submit       3.0 ms
|- spare               9.5 ms   <- the headroom is a feature, not waste
```

The spare 9.5 ms is what keeps a weaker machine at 60 fps. When measured headroom drops
below 6 ms, content work stops until it is back.

**Scope: 4 to 6 hours of play.** 25-35 rooms, ~12 abilities, 1 ending. Scope grows only by
an explicit dated decision.

### Rules that follow from the budget

- No heap allocation in a system that runs every frame: no `Vec::push`, no `format!`, no
  `collect()` in the per-frame path. Pre-allocate at load.
- Never write a performance number into any document from memory. Measure it, then write
  the number with the date it was measured.
- A frame-time readout and Tracy profiling ship before the first enemy does. The budget is
  a claim with no evidence until something prints real numbers.

## What the game is

**Unwritten** — a desktop-first, single-player, dark-fantasy game that teaches Vim motions
through play.

- You are a nameless wanderer who wakes under the ruins of a fallen kingdom. No memory,
  no voice, no knowledge of the world.
- You alone can read fragments of an ancient language, **The First Script**. That language
  controls how the world works.
- Inscriptions found in the world unlock abilities. Abilities open movement, combat,
  puzzles and new areas.
- Core idea: learn the language, understand the world, discover who you are.

Inspirations: Hollow Knight (exploration, world design), original Diablo (isometric
camera), Vim (the input model itself).

## Stack

| Part | Choice |
|---|---|
| Language | Rust (toolchain 1.100.0 on this machine) |
| Engine | Bevy |
| Physics | Avian2D |

Check the real versions in `Cargo.lock` before you use an API. Bevy's API changes between
minor releases, so never write Bevy code from memory — read the docs for the pinned
version.

## Commands

Standard Cargo. No project-specific runner exists yet.

```bash
cargo run                      # run the game (debug)
cargo run --release            # run with optimisations
cargo check                    # fast type check, no binary
cargo clippy --all-targets -- -D warnings
cargo fmt --all
cargo test                     # all tests
cargo test <name>              # one test, by substring of its name
cargo test <name> -- --exact --nocapture   # exactly that test, with println output
```

If a `justfile` is added later, prefer `just` over raw cargo and document the recipes here.

## Design notes that span files

These are the decisions a single file will not show.

**Vim input is a mode machine, not a keymap.** A key press means nothing on its own. The
game must hold a pending-command buffer: optional count, then operator, then motion
(`3dw`). Parse it as `count? operator? motion`, and keep normal / insert / visual as
explicit states. Put this in its own crate or module with no Bevy types in it, so the
parser can be unit tested without starting an app.

**Abilities gate the parser, not the world.** An inscription grants a motion or operator.
The world is built assuming every motion exists; the parser refuses the ones not yet
learned. That keeps level design free of ability checks.

**Read scancodes, never characters.** `hjkl` is a position on the keyboard, not a letter.
On AZERTY, Dvorak or a Cyrillic layout the key where `h` sits sends something else. The
input layer reads physical key positions and the UI displays the player's own letters.
This is decision one of the code.

**Fixed timestep.** Physics steps at a fixed 60 Hz, decoupled from render rate, or the game
plays differently on a fast machine.

**Isometric view, 2D physics.** Avian2D is a 2D engine. The camera is isometric only in
how the world is drawn and how world coordinates map to the screen. Keep that projection
in one place, so collision and rendering never disagree.

## Rules for this repository

- Authorship is Mohammed Sohail alone. No co-author line, no "generated with" line, in any
  commit, pull request or issue.
- Do not run git or `gh` commands that write. Print them in one copy-ready block instead.
  Read-only inspection is fine.
