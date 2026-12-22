# Unwritten — Requirements

Decided 2026-12-13. The performance budgets were removed on 2026-12-19 (decision D,
section 2). The remaining numbers are platform and distribution limits. A change to a row
needs a new dated row under Open decisions, with the reason.

## 1. Platforms

**Desktop only, forever.** Windows, Linux, macOS. No phone, no tablet, no web,
no console.

The input layer assumes a desktop setup permanently: physical keyboard, mouse,
and optional standard game controller (SDL3 Gamepad API). No touchscreen or
console abstractions.

Decided 2026-12-13, updated 2026-12-22 (Decision G) — **Vim** (`hjkl` + The
Black Brand) remains the default experience and primary design. **Normal**
(`WASD` + Arrows) and **Controller** (D-pad / left stick) are supported as full
separate gameplay control modes in Settings that skip or adapt Vim-only
mechanics across floors. Menus always accept keyboard, mouse, and controller.

### Order: Linux first

Decided 2026-12-13. **Linux first, Windows second, macOS third.** This is build
and release order, not a cut. All three remain targets.

Why: the development machine is Linux, so the first platform is the one that
gets tested every single day. It also defers the only recurring cost in the
project — Apple charges $99/year for the Developer ID needed to notarize a macOS
build, and Steam *requires* that notarization. Nothing is owed until the Mac
build is actually made.

Windows has no signing fee; it shows a SmartScreen warning until install volume
clears it. Linux has no signing requirement at all.

## 2a. Linux specifics

Measured on the development machine 2026-12-13:

| Fact | Value | Command |
|---|---|---|
| Session | Wayland, Hyprland | `echo $XDG_SESSION_TYPE` |
| glibc | 2.44 | `ldd --version \| head -1` |
| GPU | AMD Lucienne, integrated, `amdgpu` | `lspci -nnk \| grep -iA2 vga` |

**The glibc trap.** glibc is forward-compatible, not backward. A binary built
against 2.44 will not start on Ubuntu 24.04 (2.39) or Debian 13 (2.41). Release
builds must therefore be produced inside a container with an older glibc, not on
the development machine. Decide the oldest supported glibc before the first
release build, and test the artifact on that distro, not on this one.

**Wayland.** The dev session is Wayland. Bevy's `x11` feature is a default and
`wayland` has moved in and out of the defaults between releases, so when Bevy is
pinned, read that version's own `Cargo.toml` `[features]` section and enable
`wayland` explicitly if it is absent. Symptom of getting it wrong: the game
still runs, but through XWayland, with worse input latency and blurry scaling —
it looks like it works, which is why it must be checked and not assumed.

**The dev machine is not the floor.** The integrated AMD GPU is the right *class*
of hardware but clearly faster than an Intel UHD 620. So when performance work
eventually starts (see section 2), "fine because it runs here" will not be
evidence. It is not a concern during the building phase.

**Packaging.** Steam needs no Linux package format — it ships a plain directory
in a depot. A direct download needs one format chosen later; AppImage is the
single-file option, Flathub is the discovery option. Not needed until release.

**Audio.** Target PipeWire, which presents an ALSA and PulseAudio interface to
applications. No special handling expected, but it is untested until there is
sound.

## 2. Performance — deferred

**Decision D, 2026-12-19. There is no performance budget during the building
phase.** It was removed on this date. Make the game first, then optimise it.

The previous version of this section set a 8 ms frame budget, a 200 MB RAM cap, a
256 MB VRAM cap and a "zero heap allocations in the per-frame path" rule, and it
made content work stop whenever measured headroom fell below 6 ms. All of that is
withdrawn. Nothing in this project is now blocked, rejected or rewritten for a
performance reason.

The reason: a budget is a claim about a game that does not exist yet. Not one
floor, enemy, spell or save file is built, so every number above was guessed
against an imagined workload. Enforcing a guess costs real design time and buys
nothing measurable. Bob Nystrom, *Game Programming Patterns*, "Architecture,
Performance, and Games": *"it's easier to make a fun game fast than it is to make
a fast game fun"*, and *"keep the code flexible until the design settles down and
then tear out some of the abstraction later to improve your performance"*.

### What replaces it

**Code quality, not speed.** The rules in `AGENTS.md` that are about clarity all
stand and are now the only gates: no comments, write less code, no abstraction
before the third use, fix the cause not the instance, `-Werror`, `clang-tidy`,
`clang-format`, tests pass. None of those are performance rules and none are
relaxed.

**Write the obvious thing.** A `std::vector` that allocates, a `std::string`
that copies, a `std::format` in a draw call — all allowed. Do not hand-roll a
pool, a fixed buffer or an arena to avoid an allocation nobody has measured.

### What is still true, and is not a gate

These are facts about the target machine, kept so there is something to optimise
toward later. They do not block any change now.

| Resource | Target machine | Reference part |
|---|---|---|
| CPU | 4 threads, ~2.5 GHz | Intel i5-7200U |
| GPU | integrated | Intel UHD 620 |
| System RAM | 8 GB total | — |
| Screen | 1920x1080 | — |

60 fps on that machine is still the goal at ship. It is a goal, not a budget: it
is checked once, near the end, not on every change.

**The 150 MB installed size still stands**, because it is a distribution limit,
not a performance one, and because decision C leans on it as the thing that wins
over floor count.

### When performance work starts

Not on a date and not on a guess. It starts when **one** of these is true:

1. The game is content-complete enough to play end to end, so there is a real
   workload to profile.
2. It visibly stutters on the dev machine while playing, not while benchmarking.

Then, and only then: build with `-DUNWRITTEN_PROFILE=ON`, read Tracy, fix the
worst thing, measure again. Profile first, optimise second. Never the reverse.

### The one rule that survives

**Never write a performance number into any document from memory.** Measure it,
then write the number with the date it was measured. This rule is about honesty,
not speed, so removing the budget does not remove it — it makes it matter more,
because the numbers in this file are now the only ones left and every one of
them must be real.

## 3. Size of the game

**4 to 6 hours of play.** Small and sharp.

| Thing | Target |
|---|---|
| Floors / screens | **No fixed limit.** The spell list sets the count. See 3c and `docs/floors.md` |
| Abilities (inscriptions) | **The whole `vimtutor` syllabus** — Chapter 1 (Lessons 1–7) and Chapter 2 (text objects, registers, marks). The exact list is §3c. |
| Endings | 1 |
| Installed size | 150 MB |

Decided 2026-12-13 — every floor can be hand-tuned at this scale, and the project
can actually finish. Scope grows only by an explicit dated decision.

**Changed 2026-12-19 (decision B below):** the ability scope was Chapter 1 only.
It is now both chapters. No budget in this document changed with it.

**Changed 2026-12-19 (decision C below):** the floor count was capped at 25 to 35.
The cap is removed. The floor count is now an output of the spell list, not an
input to it. The 4-to-6-hour figure is also no longer a cap; it is an estimate
that will be replaced by a measured playthrough time.

## 3a. Core gameplay pillars

Decided 2026-12-13:

| Pillar | Choice | Reason |
|---|---|---|
| Camera view | **3/4 Top-Down** | Tested isometric in greybox on 2026-12-13; tilted `hjkl` added friction. Straight floor grid keeps `hjkl` exact while wall height and 3/4 sprites keep the dark-fantasy depth. |
| Movement | **Grid / tile-based** | 1 press of `l` = 1 tile, `3l` = 3 tiles; crisp and exact for Vim counts. |
| Pacing | **Real-time with slow-mo on pending command** | Enemies move live at 60 Hz; time slows while a count or operator is pending so typing `3dw` feels tactical, not frantic. |
| Floors | **Data-driven tile grids** | Floors (walls, floor, pillars, inscriptions, spawns) are defined as data, never hardcoded bounds, so adding a floor is adding data, not code. This is what makes an uncapped floor count affordable. |

## 3b. Art direction

Decided 2026-12-14. This closes Open Decision A.

| Choice | Value | Reason |
|---|---|---|
| Style | **Pixel art**, hand-drawn | Pre-rendered means doing the 3D work *and* the 2D work. 2D wins at low resolution with few animation frames, which is exactly this project's shape. |
| Base resolution | **640x360** | The only common 16:9 base that scales by a whole number to every desktop size: 720p x2, 1080p x3, 1440p x4, 4K x6. A fractional scale makes some pixels 2 wide and some 3 wide, which looks blurry and wobbly. |
| Tile size | **32x26 px** | 32 wide keeps the floor grid square in plan; 26 high is the 3/4 foreshortening. 20x11 tiles fit on screen at 640x360. |
| Palette | **Nyx8**, 8 colours | Decided 2026-12-14. Fixed palette keeps the look consistent and the art decisions small. Eight is enough because the floor is one hue; the warm tones are reserved for what the player must see. |
| Animation cap | **4 frames x 4 animations** per character (idle, walk, cast, hit) | The cost of pixel art is frames, not sprites. This is an art-production limit, not a performance one, so decision D does not lift it. |

### The palette

**Nyx8**, by Javier Guerrero. Source: <https://lospec.com/palette-list/nyx8>,
fetched 2026-12-14. Public list, free to use.

| Hex | Value | Band | Used for |
|---|---|---|---|
| `#08141e` | 18 | dark | the void outside the floor, shadows |
| `#0f2a3f` | 36 | dark | floor |
| `#20394f` | 54 | dark | wall tops, floor variation |
| `#4e495f` | 75 | mid | pillar bodies |
| `#816271` | 104 | mid | pillar lit edges |
| `#997577` | 124 | mid | damage, embers |
| `#c3a38a` | 166 | bright | reserved for the hero |
| `#f6d6bd` | 216 | bright | The Black Brand, inscriptions |

Value is the greyscale brightness, 0-255. The bands are the brightness rule
below. The cold blues are the dead kingdom; the warm creams are the only living
things, which is why they are reserved for the player, enemies and the Black Brand.

### The brightness rule

Value (light vs dark), not hue, tells the player what matters. A player
glancing quickly, or a colourblind player, reads brightness first.

| Palette band | Used for |
|---|---|
| dark, 0-25% | floor, walls, anything static |
| mid, 30-60% | scenery you can interact with (pillars, doors) |
| bright, 75-100% | hero, enemies, inscriptions — **only these** |

Nothing in the background may enter the bright band.

**Enforced, not remembered:** `F1` in the running game redraws the frame in
greyscale. If an enemy cannot be found instantly in greyscale, the art is wrong.
Added to `src/main.cpp` 2026-12-14.

### Light, not flat fill

Decided 2026-12-14, after the first greybox looked flat and lifeless. Three
rules, all cheap, all in `src/main.cpp`:

1. **Vignette.** Every tile is multiplied by a light factor that falls off with
   distance from the floor centre. A uniformly lit floor reads as a spreadsheet;
   falloff reads as a floor with a light in it.
2. **One light direction.** Pillars are lit on their left edge and cast a
   shadow down-right. Every object obeys the same direction or the scene
   stops reading as a space.
3. **Seams, not outlines.** The tile grid is drawn as a 1 px dark seam on the
   top and left of each tile, never as a lighter outline around it. The grid
   must stay countable — `3l` depends on it — but it is floor stonework, not
   debug UI.

### Silhouette, not colour

Two things the player must tell apart never differ by colour alone. They differ
by **shape**. Shape survives greyscale, distance and colourblindness; colour
survives none of them. The patrol enemy is a triangle and the inscription is a
rectangle outline, measured against the F1 greyscale view on 2026-12-14.

### VRAM is not the constraint

Measured 2026-12-14. The 256 MB VRAM cap this paragraph argued against was itself
removed on 2026-12-19 (decision D), so the conclusion now holds twice over. The
arithmetic is kept because it is the reason no atlas work is needed.

One 2048x2048 RGBA8 atlas = 2048 x 2048 x 4 bytes = **16 MB**. Four atlases =
64 MB, and at 32x26 tiles one atlas holds over 4000 sprites. No mipmaps (they blur pixel art) and no GPU texture compression
(it adds artefacts to flat colour for a saving not needed). The real risk to the
150 MB disk cap is audio, not art.

## 3c. The spell list

Decided 2026-12-19. This is the whole `vimtutor` syllabus, read on 2026-12-19
from the installed tutor source, not from memory:

```
nvim --version                                    -> NVIM v0.12.6
/usr/share/nvim/runtime/tutor/en/vim-01-beginner.tutor   Chapter 1, Lessons 1-7
/usr/share/nvim/runtime/tutor/en/vim-02-beginner.tutor   Chapter 2
```

`vimtutor` is not installed on the dev machine; only `nvim` is. `:Tutor` reads
the two files above, so they are the authority. Measured 2026-12-19:
`command -v vimtutor` printed nothing.

A command is in one of three states. Nothing is in a fourth.

- **Spell** — the player casts it in the world. It gets an inscription, a floor
  that teaches it, and an enemy that tests it.
- **System** — it exists, but as a game verb, not a learned spell. Modes, undo,
  escape.
- **Cut** — it is in the tutor and is deliberately not in the game. The reason
  is written next to it. A cut is not an oversight.

### Chapter 1

| Lesson | Commands | State |
|---|---|---|
| 1 | `h` `j` `k` `l` | Spell — Step. Starting ability |
| 1 | `<Esc>` | System — leave a mode, clear a pending command |
| 1 | `i` | Spell — Scribe (Insert) |
| 1 | `A` | Spell — Scribe at the end of the line |
| 1 | `x` | Spell — Strike one tile |
| 1 | `:w` `:wq` `:q` `:q!` | System — save slot (`:w`), save & quit (`:wq`), quit (`:q`), quit without saving (`:q!`). Reinstated 2026-12-20 (Decision F) |
| 2 | `w` `e` `b` `$` `0` | Spell — Leap and Edge Dash |
| 2 | `2w` `3e` and any `count` prefix | Spell — Amplify |
| 2 | `d` + motion, `dw` `d$` `de` `d2w` | Spell — Sever |
| 2 | `dd` `2dd` | Spell — Sever a whole row |
| 2 | `u` | Spell — Rewind |
| 2 | `U` | Cut — line-level undo has no meaning on a tile grid |
| 2 | `<C-r>` | Spell — Rewind forward (redo) |
| 3 | `p` `P` | Spell — Put (half of Echo) |
| 3 | `r` `rx` | Spell — Overwrite one tile |
| 3 | `c` `ce` `c$` + motion | Spell — Sever, then Scribe, in one cast |
| 4 | `<C-g>` | System — the HUD position readout |
| 4 | `G` `gg` `{count}G` | Spell — Ascend / Descend to a row |
| 4 | `/` `?` `n` `N` | Spell — Seek. Finds a rune or an enemy by name |
| 4 | `<C-o>` `<C-i>` | Spell — Retrace. Walk the jump history |
| 4 | `%` | Spell — Pair. Jumps between matched gate runes |
| 4 | `:s/old/new/` and its `g` `c` `%` `#,#` forms | Spell — Rewrite, the Zone 3 / final-boss spell |
| 5 | `v` | Spell — Sight (Visual) |
| 5 | `:!{cmd}` `:r` | Cut — no shell, no external file read in the world (`:w` reinstated as System in Decision F) |
| 6 | `o` `O` | Spell — Scribe a new row above or below |
| 6 | `a` | Spell — Scribe after the tile |
| 6 | `R` | Spell — Overwrite, held |
| 6 | `y` `yw` `yy` | Spell — Yank (the other half of Echo) |
| 6 | `:set ic` `:set hls is` `:set noic` `:set invic` `:nohlsearch` `\c` | Cut — editor configuration, not a world verb |
| 7 | `<F1>` `:help` `<C-w><C-w>` `<C-d>` `<Tab>` `<S-Tab>` `:e $MYVIMRC` | Cut — help, windows and completion are editor chrome |

### Chapter 2

| Group | Commands | State |
|---|---|---|
| Text objects | `iw` `aw`, `i(` `a(` `ib` `ab`, `i[` `a[`, `i{` `a{`, `i<` `a<`, `i"` `a"`, `it` `at`, `ip` `ap`, `is` `as` | Spell — Grasp. Any operator takes one |
| Shown forms | `diw` `daw` `ciw` `yiw` `di(` `dib` `da(` `dab` `dip` `vap` `das` `gqiw` `gUit` `va"p` | Spell — the above, cast with an operator |
| Named registers | `"a` through `"z`, e.g. `"ayiw` `"sdiw` `"cdd` `"ap` | Spell — Vessels. 26 named stores |
| Numbered registers | `"0` through `"9`, `"7p` | System — the kill ring behind Echo |
| Special registers | `"_` blackhole, `"-` small delete, `"=` expression, `"+` `"*` clipboard | `"_` is a Spell (Unmake, destroys with no echo). `"=` `"+` `"*` are Cut — no OS clipboard, no expression evaluator in the world |
| Insert-mode paste | `<C-r>a` | Spell — pour a Vessel while in Scribe |
| Insert-mode paste | `<C-r>=` `<C-r>+` | Cut — follows `"=` and `"+` |
| Marks | `m[a-zA-Z0-9]`, `'a`, `` `a ``, `d'a` | Spell — Anchor. Set a return point, leap to it, sever to it |
| Inspect | `:reg` | System — a debug panel, not a spell |

### What this costs the parser

Nothing structural. The grammar stays `count? operator? (motion | text-object)`.
A text object is `i` or `a` followed by one character, reached only when an
operator is already pending or the mode is Visual. A register prefix is `"`
followed by one character, parsed before the count. The full grammar is:

```
["<reg>] [count] operator ["<count>] (motion | i<obj> | a<obj>)
["<reg>] [count] (motion | standalone-command)
```

Everything a spell needs is already in `src/vim_parser.hpp`: the ability bitmask
gates each one, so a text object that is not yet learned is refused by the
parser and the world never has to know.

## 4. Open decisions

| # | Question | Needed by | Status |
|---|---|---|---|
| A | Art direction (pixel art / pre-rendered sprites / hand-painted) | before any art asset is made | **CLOSED 2026-12-14** — see 3b |
| B | Does the spell list cover `vimtutor` Chapter 2 as well as Chapter 1? | before the Zone 3 spell list is fixed | **CLOSED 2026-12-19** — yes, both chapters. See 3c |
| C | Is the floor count capped? | before floors are authored | **CLOSED 2026-12-19** — no. The cap is removed |
| E | What is a floor called, and how much does one hold? | before the second floor is authored | **CLOSED 2026-12-19** — "floor". 12 tasks target, 16 cap, ~150 presses |
| F | Should `:wq` and `:q!` work as save/quit commands? | once save slots exist | **CLOSED 2026-12-20** — yes, as System verbs (`:w`, `:wq`, `:q`, `:q!`), with Auto-Save toggle in Settings |
| G | Should gameplay support Normal (`WASD`/Arrows) and Controller modes alongside Vim? | before Floor 2 | **CLOSED 2026-12-22** — yes. Full separate gameplay presets (`Vim`, `Normal`, `Controller`) in tabbed Settings; menus always accept keyboard, mouse, and controller |

Decision B, 2026-12-19. The reason: Chapter 1 alone has no text objects, and a
text object is the one Vim idea that changes how a player thinks. `diw` is not a
bigger `dw`; it is "act on the thing I am standing in, from anywhere inside it",
which is a different mental model and a better late-game spell than another
motion. Registers and marks give Zone 3 two mechanics it did not have: a named
store (`"ayiw`) and a return point (`ma` / `` `a ``). The cost is bounded,
because the parser already takes `count? operator? motion` and a text object is
one more branch in the motion slot, not a new system.

Decision C, 2026-12-19. The reason: the 25-to-35 cap was set on 2026-12-13,
when the spell list was "~12 spells". The list is now the whole `vimtutor`
syllabus, 29 spells, and a cap written for twelve spells silently becomes a
pressure to teach a spell badly or not at all. Teaching quality is the product;
the floor count is a side effect of it. So the count is uncapped and every spell
in 3c gets the space it needs.

What this does **not** relax. The caps that protect the player's machine and the
project's ability to finish are untouched:

- The 150 MB installed size stands. Floors are data files; if the count ever
  threatens that number, the number wins.
- Every floor is still hand-tuned. Uncapped is not procedural. The only
  generated content in the game is the Unwritten Depths.
- The spell list in 3c is still closed. Removing the floor cap does not permit a
  new Vim feature.

The real cost of removing the cap is time, and that cost is accepted
deliberately: this project has no deadline, and an under-taught spell is a worse
failure than a late one.

The 150 MB disk cap stands whatever is drawn. Do not buy or commission art until the beauty room below passes.

### The beauty room test

One floor, the first floor, is the proof. It passes only when all four are true:

1. 640x360 at a whole-number scale, and a 1-pixel line is exactly N screen
   pixels wide everywhere, never N-1 or N+1.
2. Desaturated with `F1`, the hero and the enemy are still the first things seen.
3. Someone who has not seen the game can say which tiles are floor and which are
   wall, without being told.

No second floor is drawn until the first one passes.

Decision E, 2026-12-19. Two parts.

**The word is "floor".** "Room" and "hall" were both used before this date, and
neither carries direction. The game is a descent: floor 1 is the surface and the
last floor is the bottom. The Unwritten Depths sit below even that. "Floor"
states the shape of the game in one word, so it replaces both. The rename
touches this file, `AGENTS.md`, `docs/story.md`, `docs/roadmap.md`,
`docs/art-brief.md`, `docs/floors.md` and `docs/floors/`. The one exception is
"the beauty room test" in section 3b, because that names a production step, not
a place in the game.

**How much a floor holds.**

| Number | Value | What it is |
|---|---|---|
| Task target | 12 | What a floor should hold |
| Task cap | 16 | Past this, split the floor |
| Hard stop | 20 | Never. The player cannot hold 20 tasks in one map |
| Press ceiling | about 150 | The real limit |

A task is one thing the player must do. Tasks are the count a designer works
with, but presses are the limit, because one task costs 1 press and another
costs 14. A floor of about 150 presses takes a learner 4 to 6 minutes. That is
one sitting, and a floor must be finishable before the player gets up.

The task count rises as the player descends. A late floor holds more tasks for
the same presses, because the spells are faster. The descent gets denser, not
longer.

**150 was an estimate made on 2026-12-19.** It assumed about two presses a
second at a learner's speed. **First measurement, 2026-12-19:** an automated
playthrough of the built game cleared floor 1 in **145 presses with 0 falls**,
every task done. That is a perfect run by a robot that never took a wrong turn,
so it is a floor on the real cost, not a mean. A human playtest still has to
replace it. The 150 ceiling survives the first measurement, which is weak
evidence for it and not proof.

## 5. Known problems to solve before they bite

1. **`hjkl` is a physical key position, not a letter.** On AZERTY, Dvorak or a
   Cyrillic layout, the key where `h` sits does not send `h`. Read **scancodes**,
   not characters, and display the player's own letters in the UI. This shapes
   the entire input layer; it is decision one of the code.
2. **Fixed timestep.** Physics steps at a fixed 60 Hz, decoupled from render
   rate, or the game plays differently on a fast machine. Set once, never
   revisited.
3. **Save files outlive the code.** Version every save from the first one. Write
   to a temp file and rename, so a crash mid-save cannot destroy a player's run.
4. **Shipping costs money and calendar, not code.** macOS requires a $99/year
   Apple developer account to sign and notarize, or the app will not launch.
   Windows shows a SmartScreen warning until install volume clears it. Linux
   needs a packaging choice (AppImage or Flatpak).
5. **Text is the theme and text is expensive.** The Black Brand is carved on
   walls. Glyph atlases and in-world readable text are a real VRAM and
   draw-call cost. Not a blocker during the building phase (decision D), but the
   first thing to look at when performance work starts.
