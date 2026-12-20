line_limit := "400"

build:
    cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_C_COMPILER=clang
    cmake --build build

test: build
    ctest --test-dir build --output-on-failure

comments:
    tokei src tests --output json | jq -e '[.[] | select(type == "object") | .comments // 0] | add == 0'

tidy: build
    clang-tidy -p build $(fd -e cpp . src tests)

format:
    clang-format -i $(fd -e cpp -e hpp . src tests)

format-check:
    clang-format --dry-run --Werror $(fd -e cpp -e hpp . src tests)

lines:
    #!/usr/bin/env bash
    set -euo pipefail
    fail=0
    for f in $(fd -e cpp -e hpp . src tests); do
        n=$(awk '!/^[[:space:]]*$/ && !/^[[:space:]]*#include/' "$f" | wc -l)
        if [ "$n" -gt {{line_limit}} ]; then
            printf '%6d  %s\n' "$n" "$f"
            fail=1
        fi
    done
    exit $fail

check: test comments format-check tidy lines

play:
    hyprctl eval 'hl.dispatch(hl.dsp.exec_cmd("[workspace 4] {{justfile_directory()}}/build/unwritten"))'
