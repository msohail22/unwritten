# Unwritten — Requirements

Decided 2026-12-13. Every number here is a budget, not a hope. A change to a row
needs a new dated row under Open decisions, with the reason.

## 1. Platforms

**Desktop only, forever.** Windows, Linux, macOS. No phone, no tablet, no web,
no console.

The input layer may therefore assume a physical keyboard permanently. This is
the single biggest simplification in the project: do not write abstractions that
hedge against a touchscreen.

Decided 2026-12-13 — the whole game is keyboard motions. A device without a
keyboard would need a second control scheme, which is a second game.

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
of hardware but clearly faster than an Intel UHD 620. Performance is therefore
never "fine because it runs here". The frame-time readout is the only evidence.

**Packaging.** Steam needs no Linux package format — it ships a plain directory
in a depot. A direct download needs one format chosen later; AppImage is the
single-file option, Flathub is the discovery option. Not needed until release.

**Audio.** Target PipeWire, which presents an ALSA and PulseAudio interface to
applications. No special handling expected, but it is untested until there is
sound.

## 2. Hardware floor

The game must hold a solid 60 fps on a 2017 office laptop with no discrete GPU.

| Resource | Budget | Reference part |
|---|---|---|
| CPU | 4 threads, ~2.5 GHz | Intel i5-7200U |
| GPU | integrated | Intel UHD 620 |
| VRAM | 256 MB, shared | — |
| System RAM | 8 GB total, **200 MB ours** | — |
| Disk installed | **150 MB** | — |
| Screen | 1920x1080 | — |

### Frame budget

16.6 ms is the whole frame. We spend 8 ms. The rest is headroom, and the
headroom is a feature, not waste: it is what keeps a weaker machine at 60 fps.

```
one frame, 16.6 ms
|- input + vim parse   0.1 ms   must be imperceptible
|- game simulation     2.0 ms
|- physics (Avian2D)   2.0 ms
|- render submit       3.0 ms
|- spare               9.5 ms
```

Rules that follow from the budget:

- **Zero heap allocations in the per-frame path.** No `Vec::push`, no `format!`,
  no `collect()` in a system that runs every frame. Pre-allocate at load.
- When measured headroom drops below 6 ms, content work stops until it is back.
- Never write a performance number into this file from memory. Measure it, then
  write the number with the date it was measured.

### Measurement comes first

A frame-time readout and Tracy profiling ship before the first enemy does. The
budget above is a claim with no evidence until something prints the real numbers.

## 3. Size of the game

**4 to 6 hours of play.** Small and sharp.

| Thing | Target |
|---|---|
| Rooms / screens | 25 to 35 |
| Abilities (inscriptions) | **The `vimtutor` syllabus** (Lessons 1–7: core motions, counts, operators `d`/`c`/`y`/`p`, `u`, visual mode `v`, search/jumps) |
| Endings | 1 |
| Installed size | 150 MB |

Decided 2026-12-13 — every room can be hand-tuned at this scale, and the project
can actually finish. Scope grows only by an explicit dated decision.

## 3a. Core gameplay pillars

Decided 2026-12-13:

| Pillar | Choice | Reason |
|---|---|---|
| Camera view | **3/4 Top-Down** | Tested isometric in greybox on 2026-12-13; tilted `hjkl` added friction. Straight floor grid keeps `hjkl` exact while wall height and 3/4 sprites keep the dark-fantasy depth. |
| Movement | **Grid / tile-based** | 1 press of `l` = 1 tile, `3l` = 3 tiles; crisp and exact for Vim counts. |
| Pacing | **Real-time with slow-mo on pending command** | Enemies move live at 60 Hz; time slows while a count or operator is pending so typing `3dw` feels tactical, not frantic. |
| Rooms | **Data-driven tile grids** | Rooms (walls, floor, pillars, inscriptions, spawns) are defined as data, never hardcoded bounds, so building 25–35 rooms is adding data, not code. |

## 3b. Art direction

Decided 2026-12-14. This closes Open Decision A.

| Choice | Value | Reason |
|---|---|---|
| Style | **Pixel art**, hand-drawn | Pre-rendered means doing the 3D work *and* the 2D work. 2D wins at low resolution with few animation frames, which is exactly this project's shape. |
| Base resolution | **640x360** | The only common 16:9 base that scales by a whole number to every desktop size: 720p x2, 1080p x3, 1440p x4, 4K x6. A fractional scale makes some pixels 2 wide and some 3 wide, which looks blurry and wobbly. |
| Tile size | **32x26 px** | 32 wide keeps the floor grid square in plan; 26 high is the 3/4 foreshortening. 20x11 tiles fit on screen at 640x360. |
| Palette | **Nyx8**, 8 colours | Decided 2026-12-14. Fixed palette keeps the look consistent and the art decisions small. Eight is enough because the floor is one hue; the warm tones are reserved for what the player must see. |
| Animation cap | **4 frames x 4 animations** per character (idle, walk, cast, hit) | The cost of pixel art is frames, not sprites. This is a budget like the 8 ms, not a hope. |

### The palette

**Nyx8**, by Javier Guerrero. Source: <https://lospec.com/palette-list/nyx8>,
fetched 2026-12-14. Public list, free to use.

| Hex | Value | Band | Used for |
|---|---|---|---|
| `#08141e` | 18 | dark | the void outside the room, shadows |
| `#0f2a3f` | 36 | dark | floor |
| `#20394f` | 54 | dark | wall tops, floor variation |
| `#4e495f` | 75 | mid | pillar bodies |
| `#816271` | 104 | mid | pillar lit edges |
| `#997577` | 124 | mid | damage, embers |
| `#c3a38a` | 166 | bright | reserved for the hero |
| `#f6d6bd` | 216 | bright | The First Script, inscriptions |

Value is the greyscale brightness, 0-255. The bands are the brightness rule
below. The cold blues are the dead kingdom; the warm creams are the only living
things, which is why they are reserved for the player, enemies and the Script.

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
   distance from the room centre. A uniformly lit room reads as a spreadsheet;
   falloff reads as a room with a light in it.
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

One 2048x2048 RGBA8 atlas = 2048 x 2048 x 4 bytes = **16 MB**. Four atlases =
64 MB, a quarter of the 256 MB cap, and at 32x26 tiles one atlas holds over
4000 sprites. No mipmaps (they blur pixel art) and no GPU texture compression
(it adds artefacts to flat colour for a saving not needed). The real risk to the
150 MB disk cap is audio, not art.

## 4. Open decisions

| # | Question | Needed by | Status |
|---|---|---|---|
| A | Art direction (pixel art / pre-rendered sprites / hand-painted) | before any art asset is made | **CLOSED 2026-12-14** — see 3b |

No open decisions. The 150 MB disk cap and 256 MB VRAM cap stand whatever is
drawn. Do not buy or commission art until the beauty room below passes.

### The beauty room test

One room, the first room, is the proof. It passes only when all four are true:

1. 640x360 at a whole-number scale, and a 1-pixel line is exactly N screen
   pixels wide everywhere, never N-1 or N+1.
2. Desaturated with `F1`, the hero and the enemy are still the first things seen.
3. Telemetry still reports CPU work under the 8 ms budget.
4. Someone who has not seen the game can say which tiles are floor and which are
   wall, without being told.

No second room is drawn until the first one passes.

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
5. **Text is the theme and text is expensive.** The First Script is written on
   walls. Glyph atlases and in-world readable text are a real VRAM and
   draw-call cost inside the 256 MB figure.
