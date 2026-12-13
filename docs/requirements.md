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
| Abilities (inscriptions) | ~12 — the core motions plus 2 or 3 operators |
| Endings | 1 |
| Installed size | 150 MB |

Decided 2026-12-13 — every room can be hand-tuned at this scale, and the project
can actually finish. Scope grows only by an explicit dated decision.

## 4. Open decisions

| # | Question | Needed by | Status |
|---|---|---|---|
| A | Art direction (pixel art / pre-rendered sprites / hand-painted) | before any art asset is made; after the input layer and the vertical slice greybox | OPEN as of 2026-12-13 |

Until A is answered, the 150 MB disk cap and 256 MB VRAM cap stand whatever the
style. Greybox everything. Do not buy or commission art.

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
