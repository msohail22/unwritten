# docs/floors

One page per floor, so the design can be seen and not only read.

- `floors.json` — the data. This is the only file you edit by hand.
- `build.py` — reads `floors.json` and writes the HTML.
- `style.css` — the Nyx8 palette from `docs/art-brief.md`.
- `index.html`, `floor-NN.html` — generated. Do not edit them.

## To change a floor

1. Edit `floors.json`.
2. Run `python3 docs/floors/build.py`.
3. Open `docs/floors/index.html` in a browser.

`docs/floors.md` stays the plan for all 26 floors. This folder holds the floors
that are designed in full.

## Each floor page has

| Part | What it is |
|---|---|
| Title card | The Hollow Knight card. Floor number, name, one line of mood. |
| What this floor does | The spell, the inscription, the gate, the enemy, the exit. |
| Why it exists | The reason the floor is in the game. |
| Screen by screen | A tile map for each screen, with the beat it serves. |
| Not decided yet | Open questions for review. |

A screen is 20 x 7 tiles on these maps. The real screen is 40 x 22 tiles. The
map shows shape and order, not every tile.

## To play a floor

`build.py` also writes `assets/floors/<id>.txt`. That is the file the game loads:
the four screens joined into one map, with the seam marks turned into floor.

```bash
cmake --build build
./build/unwritten
```

| Key | Does |
|---|---|
| `h` `j` `k` `l` | Step. Left, down, up, right. |
| `F1` | Greyscale, to check contrast. |
| `F5` | Respawn at the floor mouth. |
| `Esc` | Quit. |

Counts and operators are locked, because floor 1 does not teach them.

The panel lists the 13 tasks. A task clears when you step on its mark. The exit
refuses to open until all 12 before it are done.
