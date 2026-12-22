# AGENTS.md

This file provides guidance to coding agents when working with code in this repository.

## Status

Floor 1 plays end to end: menus, intro, save slots, the `hjkl` parser, lighting, combat
against thralls, the Iron Seals HUD and the exit. Everything below under "What the game
is" that is not in Floor 1 is still the agreed design, not code that exists.

## Layout

Split out of one 5425-line `main.cpp` on 2026-12-20. Every file below is a move of code
that already worked, not a rewrite.

**No file goes over 400 lines**, counting neither blank lines nor `#include` lines.
`just lines` is the check, and it runs inside `just check`. The limit is a reminder to
look for a second job hiding in a file, not a law about good code: a file that is one
job and near the limit is fine, and splitting one job across two files to satisfy the
number is worse than the file that failed it.

```
src/
  main.cpp          12 lines: boot, run, shutdown
  toggles.*         the three debug switches (F1 greyscale, F2 panel, M minimap)
  app/              the application: owns the state the frame loop touches
    app.hpp         struct App - every long-lived object, and the frame hooks
    boot.*          SDL, atlas, audio, ImGui start-up and shutdown
    run.cpp         the frame loop and the fixed-timestep accumulator
    timers.cpp      per-frame animation timers and the camera follow
    events.cpp      the SDL poll loop and mouse handling
    events_menu.cpp keys on the splash, title, slots, settings and pause screens
    events_play.cpp keys during play: vim parsing, command mode, debug toggles
    update.cpp      the fixed step: tiles entered, coins, pits, the exit
    render.cpp      the draw order for one frame
  core/             no SDL, no ImGui - unit testable
    config.hpp      every tunable number and name, in one table
    controls.hpp    ControlMode, StickDir, deadzone clamping and stick-to-dir math
    floor.*         Tile, Prop, Floor, parse_floor(text)
    progress.hpp    Progress, CoinBurst
    hero.hpp        Hero: the player's tile, step queue and attack
  sys/              the machine: files, disk, device
    assets.*        asset_path, load_floor from disk
    audio.hpp       SoundClip, Audio
    gamepad.*       SDL3 Gamepad hotplug, stick/d-pad polling, menu repeat, rumble
    save.*          Settings, SaveSlot, atomic slot writes
    input.*         scancode -> vim::Key / normal dir, menu navigation, mouse mapping
  game/
    thrall.*        enemy state machine and the hero's hitbox
  render/
    atlas.*         Sheet ids, texture loading, shade and blit
    camera.*        target_cam_x / target_cam_y / tile_rect
    terrain.*       which wall tile grows a torch, pilaster, alcove, arch
    lighting.*      the per-tile light and warmth grid
    text.*          bitmap font, serif font, diamonds, rules, modal panels
    world.*         Sprite, collect_sprites, draw_sprites
    world_internal.hpp  what the world_* files share
    world_passes.*  the floor, decal and overlay tile passes
    world_walls.*   one wall tile's sprites
    world_props.*   one prop tile's sprites
    world_lights.*  light blobs, vignette, coin bursts
  ui/
    screen_state.hpp  Screen enum and MenuState, shared by hud and menu
    hud.*           in-game HUD and the Iron Seals chain
    hud_overlays.*  floor card, hjkl guide, plaques, damage, game over
    menu.hpp        every screen's draw call and hit rect
    menu_internal.hpp  the row and volume-bar helpers
    menu.*          backdrop, splash, title, and the hit rects
    menu_slots.*    save slots, settings, pause
    menu_intro.*    the four intro slides and their word reveal
    menu_flow.*     what a menu choice does: start, load, restart, quit
    panel.*         the ImGui debug panel - the only file that includes ImGui
tests/
  vim_parser_test.cpp
  floor_test.cpp
  controls_test.cpp
```

### The build enforces the boundary

`unwritten_core` links no SDL and no ImGui. If `core/` or the parser ever includes
`<SDL3/SDL.h>`, the build fails. That is the check: the rule is not a comment, and not a
convention anyone has to remember.

| Target | Holds | Links |
|---|---|---|
| `unwritten_core` | `vim_parser`, `core/` | nothing |
| `unwritten_game` | `sys/`, `game/`, `render/`, `ui/` | `unwritten_core`, SDL3, ImGui |
| `unwritten` | `main.cpp` | `unwritten_game`, Box2D, Tracy |
| `vim_parser_tests`, `floor_tests`, `controls_tests` | `tests/` | `unwritten_core` |

Everything that is not `main.cpp` lives in `namespace uw`. `main.cpp` opens with
`using namespace uw;` because it is the application, not a library.

**`docs/requirements.md` is the source of truth for platforms, budgets and scope.** Read it
before proposing any feature. The headlines are repeated here because they constrain every
line of code.

## Hard constraints

Decided 2026-12-13. The performance budgets were removed on 2026-12-19 (decision D in
`docs/requirements.md`). What is left is platform and scope. Changing one needs a dated decision in
`docs/requirements.md`, with the reason.

**Platforms: desktop only, forever.** Windows, Linux, macOS. No phone, tablet, web or
console. The input layer may assume a physical keyboard permanently; do not write
abstractions that hedge against a touchscreen.

**Order: Linux first**, Windows second, macOS third. Build order, not a cut. Two Linux
facts that bite early, both measured 2026-12-13 on the dev machine: the session is
**Wayland/Hyprland**, so SDL must be built with Wayland support and verified (getting it
wrong silently falls back to XWayland and still "works"; `SDL_WAYLAND (Wanted: ON): ON`
in the configure output is the proof, measured 2026-12-13); and the dev
machine's **glibc is 2.44**, which is newer than any mainstream
distro, so release builds must be produced in an older-glibc container or they will not
start on users' machines.

**No performance budget.** Removed 2026-12-19 (decision D in
`docs/requirements.md`). We are in the building phase: make the game first, optimise
it later. There is no frame budget, no RAM cap, no VRAM cap and no zero-allocation
rule. Do not reject, rewrite or complicate a change for a performance reason, and do
not hand-roll a pool, arena or fixed buffer to avoid an allocation nobody has measured.
Write the obvious thing.

**Code quality is the gate instead.** Everything below about comments, writing less
code, no abstraction before the third use, and fixing the cause — plus `-Werror`,
`clang-tidy`, `clang-format` and passing tests — stands in full. None of those are
performance rules.

The target machine is still a 2017 office laptop with no discrete GPU (Intel i5-7200U,
Intel UHD 620, 8 GB RAM, 1920x1080), and 60 fps on it is still the goal at ship. It is
a goal checked once near the end, not a budget checked on every change. The **150 MB
installed size** does still stand, because it is a distribution limit, not a
performance one.

Performance work starts when the game plays end to end, or when it visibly stutters
while being played. Then: build with `-DUNWRITTEN_PROFILE=ON`, read Tracy, fix the
worst thing, measure again. Profile first, optimise second.

**Scope: the whole `vimtutor` syllabus** as the exact spell list, 1 ending. The floor
count is **not capped** — removed on 2026-12-19 (decision C in
`docs/requirements.md`), because the count is an output of the spell list, not a
budget. The hour figure, previously 4 to 6, is now an estimate to be measured, not a
target. Uncapped is not procedural: every floor is still hand-tuned, the 150 MB
installed size still wins over floor count. A floor holds about 12 tasks and never more than 16, inside a press ceiling of
about 150 (decision E in `docs/requirements.md`). The word is "floor", not "room" or
"hall". The floor-by-floor plan is `docs/floors.md`, and `docs/floors/` holds one page
per designed floor. Widened from Chapter 1 to both chapters on 2026-12-19
(decision B in `docs/requirements.md`), so text objects, registers and marks are in
scope. The command-by-command list, and which ones are deliberately cut, is
`docs/requirements.md` section 3c. Do not add a Vim feature that is not in that list
without an explicit dated decision in `docs/requirements.md`.

### The one performance rule that survives

Never write a performance number into any document from memory. Measure it, then write
the number with the date it was measured. This one is about honesty, not speed, so
removing the budget does not remove it.

## What the game is

**Unwritten** — a desktop-first, single-player, dark-fantasy game that teaches Vim motions
through play.

- You are a nameless wanderer who wakes under the ruins of a fallen kingdom. No memory,
  no voice, no knowledge of the world.
- You alone can read fragments of an ancient language, **The Black Brand**. That language
  controls how the world works.
- Inscriptions found in the world unlock abilities. Abilities open movement, combat,
  puzzles and new areas.
- Core idea: learn the language, understand the world, discover who you are.

Inspirations: Hollow Knight (exploration, world design), original Diablo (mood, ruined
world), Vim (the input model itself).

## Stack

| Part | Choice |
|---|---|
| Language | C++20 (`-std=c++20`, no compiler extensions) |
| Compiler | Clang (23.1.5 on this machine, measured 2026-12-13) |
| Build | CMake 4.5.1 + Ninja 1.13.2, out-of-tree in `build/` |
| Engine | None. Hand-written on top of SDL3. |
| Window, input, audio, GPU | SDL3 `release-3.4.22`, static |
| Physics | Box2D `v3.2.0` |
| Debug UI | Dear ImGui `v1.93.1` (debug panels only, never game UI) |
| Profiler | Tracy `v0.15.0`, off unless `-DUNWRITTEN_PROFILE=ON` |

Every dependency is pinned to a release tag in `CMakeLists.txt` and fetched with
`FetchContent`. Never track a branch. Everything links statically, so the release is one
file. Verified 2026-12-13: `ldd build/unwritten` names none of these libraries.

Four things about that build file that it no longer explains itself, because comments are
banned:

- The project enables C as well as C++ because Box2D and most of SDL are C.
- `BOX2D_VALIDATE` is forced OFF. Upstream defaults it ON, and it runs heavy per-step
  checks that cost real time per step for a correctness guarantee this game does not
  need. Not a budget decision; upstream recommends OFF for shipping builds.
- Dear ImGui ships no `CMakeLists.txt`, so its target is written out by hand: four core
  sources plus the `sdl3` and `sdlrenderer3` backends.
- `TracyClient` compiles to nothing unless `TRACY_ENABLE` is on, so a normal build pays
  nothing for having the profiler linked.

`SDL_WAYLAND` and `SDL_X11` are both ON. X11 stays as the fallback for anyone still on an
X session.

C++20 only. `std::println` and `std::print` are C++23 and will not compile — use
`<iostream>` or `<cstdio>`. Check a library's real version in `CMakeLists.txt` before you
use its API; never write library code from memory.

## Commands

Out-of-tree CMake. No project-specific runner exists yet.

```bash
# Configure once per build directory. Debug is the default. The first configure
# clones and builds SDL3, Box2D, ImGui and Tracy, so it takes a few minutes.
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_C_COMPILER=clang
cmake -S . -B build-release -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
cmake -S . -B build-prof -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DUNWRITTEN_PROFILE=ON

cmake --build build            # build
./build/unwritten              # run
cmake --build build --target clean
```

A `justfile` exists. Prefer it.

| Recipe | What it does |
|---|---|
| `just build` | configure if needed, then build |
| `just test` | build, then `ctest` |
| `just comments` | fails if `tokei` finds a comment line in `src/` or `tests/` |
| `just format-check` | `clang-format --dry-run --Werror` over every `.cpp` and `.hpp` |
| `just tidy` | `clang-tidy -p build` over every `.cpp` |
| `just lines` | fails on any file over 400 lines, blanks and `#include`s not counted |
| `just check` | all five gates, in that order |
| `just play` | launch the built game on its own Hyprland workspace |

`build/` is gitignored and fully regenerable. Never commit it, and never configure in the
source tree. `CMAKE_EXPORT_COMPILE_COMMANDS` is on, so `build/compile_commands.json`
exists for clangd and clang-tidy.

Tests are plain `assert` programs run by CTest, with no framework. A new test is one
`.cpp` in `tests/`, one `add_executable` and one `add_test`. It may link `unwritten_core`
only; if a test needs SDL, the code under test is in the wrong library.

## Design notes that span files

These are the decisions a single file will not show.

**Vim input is a mode machine, not a keymap.** A key press means nothing on its own. The
game must hold a pending-command buffer: optional count, then operator, then motion
(`3dw`). Parse it as `count? operator? motion`, and keep normal / insert / visual as
explicit states. Put this in its own translation unit with no engine or windowing types in it, so the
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

**3/4 Top-Down.** Decided 2026-12-13 after testing isometric in the greybox. The floor
grid is straight (`h` = left, `j` = down, `k` = up, `l` = right) so Vim motions have zero
directional friction, while wall front-faces, shadows, and 3/4-angle characters give the
dark-fantasy depth.

## Rules for this repository

- Authorship is Mohammed Sohail alone. No co-author line, no "generated with" line, in any
  commit, pull request or issue.
- Do not run git or `gh` commands that write. Print them in one copy-ready block instead.
  Read-only inspection is fine.

### Names say what kind of thing they are

Decided 2026-12-20. `clang-tidy` enforces both rules below, and `just tidy` runs inside
`just check`, so a wrong name fails the build.

| Shape | Used for | Example |
|---|---|---|
| `PascalCase` | types, and the values of an `enum class` | `Floor`, `Thrall`, `Tile::Wall` |
| `kCamelCase` | `constexpr` values and plain `enum` members | `kMaxLives`, `kSheetFloor` |
| `snake_case` | functions, variables, members, parameters | `parse_floor`, `cam_x` |
| trailing `_` | a private member | `Parser::mode_` |

`Floor floor = parse_floor(text);` reads as type, value, function without leaving the
line. That is the whole point: the shape answers "what kind of thing is this?" so the
reader never opens the header to find out.

The config did not change a single name. It was written by reading what `src/` already
did, which is why it passed with zero findings on the day it landed.

**A name is at least two characters.** `x`, `y`, `r`, `g`, `b` and `a` are the only
single letters allowed, and they are allowed for one mechanical reason: SDL's own types
use them (`SDL_FRect{.x, .y}`, `SDL_SetRenderDrawColor(r, g, b, a)`). A rule that forces
a second name beside the library's name makes the code worse, not better.

Everything else was renamed on 2026-12-20: 143 declarations across 48 files. The rename
found a real defect. `w` meant warmth in `world_walls.cpp` and width in `text.cpp`, in
the same folder, and the file split had moved the warmth one across a translation-unit
boundary where its declaration was no longer visible. It is now `tile_warmth`.

Two characters, not three. Three would have banned `dx`, `dy`, `cx`, `cy`, `px`, `py`
and `dt`, which are graphics convention rather than abbreviation, and would have cost
400 more renames for no reader benefit.

### Write no code comments

No comments in any source file. Not in `.cpp`, not in `.hpp`, not in `CMakeLists.txt`.
`tokei` reports zero comment lines, and that is the check.

The reason is not style. It is that a comment cannot be enforced. It goes stale, nobody
reads it, and it has no way to stop the next change. Worse, a comment that explains a
workaround makes the workaround look intentional, so the next one copies it.

So a comment is never the fix. If the thing is important, it belongs somewhere that fails
when it is broken.

So when something needs explaining, do one of these instead, in this order:

1. **Change the code** so the explanation is unnecessary. A better name, a smaller
   function, a type that makes the wrong call impossible.
2. **Make it fail.** A `static_assert`, a compiler warning promoted to an error, a CMake
   `message(FATAL_ERROR)`, a test. A rule that fails the build cannot be ignored.
3. **Write it here.** Design decisions, version pins and anything that explains *why*
   belong in this file or in `docs/requirements.md`, where they are read on purpose.

The only exception is a licence header, if a dependency's licence demands one.

### Write less code

Less code is the goal, not more. Every line is a line to maintain, read, compile and
debug, and every line is another example the next person copies.

- Prefer deleting over adding. A change that removes code and keeps the behaviour is a good
  change on its own.
- Use the library. SDL3 and Box2D already solve windowing, input, audio and physics. Do not
  rewrite what they do.
- No abstraction before the third use. No interfaces, wrappers or layers added for a future
  that is not here. The platform list is fixed and the scope is fixed, so most flexibility
  is waste.
- No feature that `docs/requirements.md` does not call for.
- Delete dead code the moment it is dead. Leaving it teaches the wrong pattern.

If a task seems to need a lot of code, say so and propose a smaller shape before writing
it. Do not write it and ask after.

### Fix the cause, not the instance

When the same mistake happens twice, do not fix it twice. Either change the API so it
cannot be written, or add a check that fails the build. A rule enforced by the compiler
costs nothing to remember.

Make architecture mechanical, not conventional. If two parts of the code must not know
about each other, the build should refuse the include.

### Prove it ran

A change to anything visible is not done until it has been run and shown. A screenshot or a
short recording goes with the change. Reading the diff is not evidence, and one successful
run only proves one path.

## Sources

Ideas above that come from outside this project, so they can be checked:

- Lauren Tan, *All Code Is Slop (Except Mine)*, AI Engineer, 2026.
  <https://www.youtube.com/watch?v=O_zcc6Xl12g>
  Official transcript: <https://ai.engineer/api/code/reading-download/transcripts/lauren-tan.md>

  Her words, from that transcript: *"the worst part about comments though is that they're
  not enforcable"*; *"we decided to just ban 99% of comments uh because they go stale
  easily"*; *"whenever you're correcting your agent, think about how you can make that a
  deterministic check"*; *"if your inner coding loop uh produces slop, then automating that
  loop just produces more"*.

  Taken from her: the no-comments rule, every correction becoming a check, architecture
  enforced by the build, and fixing the inner loop before automating anything.

  **Not from her:** "write less code". The talk never discusses code size, deleting code or
  pruning. That rule is Mohammed Sohail's, decided 2026-12-13, and the reason is this
  project's own 4-to-6-hour scope and one-person maintenance.

  Numbers quoted elsewhere for this talk, such as 65,824 comments falling to 1,227, come
  from third-party write-ups of her slides and are not in the transcript. Do not repeat them
  as measured facts.
