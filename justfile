build:
    cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_C_COMPILER=clang
    cmake --build build

test: build
    ctest --test-dir build --output-on-failure

comments:
    tokei src tests --output json | jq -e '[.[] | select(type == "object") | .comments // 0] | add == 0'

tidy: build
    clang-tidy -p build src/*.cpp tests/*.cpp

format:
    clang-format -i src/*.cpp src/*.hpp tests/*.cpp

format-check:
    clang-format --dry-run --Werror src/*.cpp src/*.hpp tests/*.cpp

check: test comments format-check tidy

play:
    hyprctl eval 'hl.dispatch(hl.dsp.exec_cmd("[workspace 4] {{justfile_directory()}}/build/unwritten"))'
