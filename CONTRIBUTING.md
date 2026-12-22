# Building & Contributing

## Build from source

Needs Clang, CMake 3.28+ and Ninja. Dependencies are fetched and built automatically, so
the first configure takes a few minutes.

```bash
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_C_COMPILER=clang
cmake --build build
./build/unwritten
```

Add `-DUNWRITTEN_PROFILE=ON` to build with the Tracy profiler switched on.

## Quality checks

A [`justfile`](justfile) wraps the build and lint gates:

```bash
just build         # configure and build
just test          # build and run unit tests
just format        # format src/ and tests/ with clang-format
just check         # run tests, zero-comment check, format check, clang-tidy, and line-limit check
```

## Stack

C++20 · Clang · CMake + Ninja · [SDL3](https://github.com/libsdl-org/SDL) (window, input,
audio, GPU) · [Box2D v3](https://github.com/erincatto/box2d) (physics) ·
[Dear ImGui](https://github.com/ocornut/imgui) (debug panels) ·
[Tracy](https://github.com/wolfpld/tracy) (profiling). No engine.

## Pull requests

1. Fork the repository and create a branch from `main`.
2. Make your changes and run `just check` — all five gates must pass.
3. Open a pull request describing what changed and why.

## Docs

- Scope, platforms and Vim syllabus: [`docs/requirements.md`](docs/requirements.md)
- Architecture, code style and agent rules: [`AGENTS.md`](AGENTS.md)
