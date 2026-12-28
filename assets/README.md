# Asset Inventory

Every file under `assets/` is grouped by whether the game loads it and whether it is shared across floors.
`art/raw/`, `art/unused/`, and this file are excluded from release installs in `CMakeLists.txt`.

## Folder layout

- `art/common/` — Active art shared across all floors (`hero/`, `enemies/`, `fx/`, `ui/`).
- `art/floor01/` — Active art specific to Floor 1 (`tiles/`, `props/`).
- `art/unused/` — Processed art files not loaded anywhere in `src/`. Safe to review and delete.
- `art/raw/` — Unprocessed source sheets used by `tools/slice_*.py` (`floor01/`, `ui/`).
- `audio/` — Active sound effects (`.wav`).
- `floors/` — Active floor layout text maps.

## Actively used (70 files)

### Common — Hero (`art/common/hero/`, 6 files)
- `hero_walk.png` — `kSheetWalk`
- `hero_run.png` — `kSheetRun`
- `hero_idle.png` — `kSheetIdle`
- `hero_attack.png` — `kSheetHeroAttack`
- `hero_death.png` — `kSheetHeroDeath`
- `hero_pit_fall.png` — `kSheetHeroPitFall`

### Common — Enemies (`art/common/enemies/`, 7 files)
- `thrall_walk.png` — `kSheetThrallWalk`
- `thrall_attack.png` — `kSheetThrallAttack`
- `thrall_death.png` — `kSheetThrallDeath`
- `boss_carno_idle.png` / `boss_carno_idle_emissive.png` — Sword-Crowned Obsidian Carnotaurus idle (`6×4`, `360×256`, foot `180,224`)
- `boss_carno_wake.png` / `boss_carno_wake_emissive.png` — Sword-Crowned Obsidian Carnotaurus wake-up (`8×1` South, `360×256`, foot `180,224`)

### Common — FX (`art/common/fx/`, 5 files)
- `radial_lights.png` — `kSheetLights`
- `dust_motes_and_runes.png` — `kSheetDecals`
- `motion_overlays.png` — `kSheetOverlays`
- `coin_spin.png` — `kSheetCoinSpin`
- `coin_pickup.png` — `kSheetCoinPickup`

### Common — UI (`art/common/ui/`, 16 files)
- `title_backdrop.png` — `kSheetTitleBackdrop`
- `title_logo.png` — `kSheetTitleLogo`
- `splash_emblem.png` — `kSheetSplashEmblem`
- `cursor.png` — custom SDL cursor (`src/app/boot.cpp`)
- `intro_01.png` .. `intro_04.png` — `kSheetIntro01` .. `kSheetIntro04`
- `hud_iron_seals.png` — `kSheetHudIronSeals`
- `hud_skull_crucible.png` — `kSheetHudSkullCrucible`
- `hud_skull_vfx.png` — `kSheetHudSkullVfx`
- `spell_box_frame.png` — `kSheetSpellBox`
- `minimap_frame.png` — `kSheetMinimap`
- `bitmap_font.png` — `kSheetFont`
- `serif_font.png` — `kSheetSerifFont`
- `serif_font_widths.txt` — glyph widths for `serif_font.png` (`src/render/atlas.hpp`)

### Floor 1 — Tiles (`art/floor01/tiles/`, 13 files)
- `floor_flagstones.png` — `kSheetFloor`
- `floor_edge_shadow.png` — `kSheetEdgeShadow`
- `wall_top.png` — `kSheetWallTop`
- `wall_front_face.png` — `kSheetWallFace`
- `wall_face_base.png` — `kSheetWallBase`
- `wall_lit_rim.png` — `kSheetWallRim`
- `side_walls.png` — `kSheetSideWalls`
- `broken_walls_top.png` — `kSheetBrokenTop`
- `cutaway_walls.png` — `kSheetCutaway`
- `interior_wall_edges.png` — `kSheetInteriorWallEdges`
- `water.png` — `kSheetWater`
- `pit.png` — `kSheetPit`
- `stairs.png` — `kSheetStairs`

### Floor 1 — Props (`art/floor01/props/`, 17 files)
- `wall_pilasters.png` — `kSheetPilasters`
- `wall_torch.png` — `kSheetTorch`
- `side_torches_left.png` — `kSheetSideTorchL`
- `side_torches_right.png` — `kSheetSideTorchR`
- `floor_brazier.png` — `kSheetBrazier`
- `pillars.png` — `kSheetPillars`
- `sarcophagus_grave_gargoyle.png` — `kSheetSarco`
- `gargoyles_side.png` — `kSheetGargoyle`
- `ruin_rubble.png` — `kSheetRuinRubble`
- `rubble_scatter.png` — `kSheetScatter`
- `moss_tufts.png` — `kSheetMoss`
- `wall_alcove_props.png` — `kSheetProps`
- `inscription_slab.png` — `kSheetInscription`
- `pressure_plate_and_gate.png` — `kSheetPlateGate`
- `exit_arch_and_monolith.png` — `kSheetArch`
- `glowing_rune_exit_arch.png` — `kSheetGlowArch`
- `passage_arch.png` — `kSheetPassageArch`

### Audio (`audio/`, 25 files) & Floors (`floors/`, 1 file)
- `audio/`: `chain_whip.wav`, `coin_pickup.wav`, `pit_fall.wav`, `thrall_die.wav`, `thrall_hit.wav`, `water_step_01.wav` .. `water_step_04.wav`, `boss_carno_stomp_01..03.wav`, `boss_carno_blade_drag_01..02.wav`, `boss_carno_wake.wav`, `boss_carno_charge.wav`, `boss_carno_bite_telegraph.wav`, `boss_carno_bite_snap.wav`, `boss_carno_tail_telegraph.wav`, `boss_carno_tail_cleave.wav`, `boss_carno_roar.wav`, `boss_carno_hit.wav`, `boss_carno_stagger.wav`, `boss_carno_death.wav`, `boss_carno_tamed_charge.wav`
- `floors/`: `floor-01.txt`

## Unused (`art/unused/`, 8 files)

None of these files are loaded anywhere in `src/`:

| File | Previous path | Notes |
|---|---|---|
| `ash_thrall_4dir.png` | `art/combat/ash_thrall_4dir.png` | Draft/source 4-dir thrall turnaround |
| `hero_attack_and_thrall_death.png` | `art/combat/hero_attack_and_thrall_death.png` | Combined source sheet (split into `hero_attack.png` and `thrall_death.png`) |
| `old_floor_flagstone.png` | `art/floor01/01_floor_flagstone.png` | Replaced by `floor01/tiles/floor_flagstones.png` |
| `wall_corners.png` | `art/floor01/07_wall_corners.png` | Sliced wall corners, never referenced |
| `minimap_room_blobs.png` | `art/floor01/40_minimap_room_blobs.png` | Sliced minimap blobs, never referenced |
| `old_pixel_hero_nameless.png` | `art/hero_nameless.png` | Early 16x24 pixel prototype from `tools/make_hero.py` |
| `coin_hud_icon.png` | `art/ui/coin_hud.png` | Sliced pouch icon, replaced by `hud_iron_seals.png` |
| `dealer_01.png` | `art/ui/dealer_01.png` | Unused NPC art (not wired on `main`) |

## Raw source art (`art/raw/`, 67 files)

- `art/raw/boss_carno/` — 3 raw Sword-Crowned Obsidian Carnotaurus sheets (`00_carno_turnaround_raw.png`, `01_carno_idle_raw.png`, `02_carno_wake_raw.png`)
- `art/raw/floor01/` — 52 raw environment/character sheets
- `art/raw/ui/` — 12 raw UI/title/intro sheets
