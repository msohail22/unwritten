# Unwritten

A desktop, single-player, dark-fantasy game that teaches Vim motions through play.

You wake under the ruins of a fallen kingdom with no memory and no voice. You alone can
read fragments of an ancient language, **The First Script**, and that language controls how
the world works. Inscriptions unlock motions; motions open movement, combat and new areas.

> Learn the language. Understand the world. Discover who you are.

**Status:** early. The build works and prints `Hello, world!`. There is no game yet.

## Build

Needs Clang, CMake 3.28+ and Ninja. Dependencies are fetched and built automatically, so
the first configure takes a few minutes.

```bash
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_C_COMPILER=clang
cmake --build build
./build/unwritten
```

Add `-DUNWRITTEN_PROFILE=ON` to build with the Tracy profiler switched on.

## Stack

C++20 · Clang · CMake + Ninja · [SDL3](https://github.com/libsdl-org/SDL) (window, input,
audio, GPU) · [Box2D v3](https://github.com/erincatto/box2d) (physics) ·
[Dear ImGui](https://github.com/ocornut/imgui) (debug panels) ·
[Tracy](https://github.com/wolfpld/tracy) (profiling). No engine.

Design and budgets: [`docs/requirements.md`](docs/requirements.md). Notes for coding
agents: [`AGENTS.md`](AGENTS.md).

## Licence

Code: not yet licensed. Placeholder art is CC0; see
[`assets/art/placeholder/SOURCE.md`](assets/art/placeholder/SOURCE.md).
