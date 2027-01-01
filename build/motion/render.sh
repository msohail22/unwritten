set -e
clang++ -std=c++20 -Isrc -Ibuild/_deps/sdl3-src/include build/motion/preview.cpp build/libunwritten_{game,core}.a build/_deps/sdl3-build/libSDL3.a -ldl -pthread -o build/motion/preview
SDL_VIDEODRIVER=dummy build/motion/preview
ffmpeg -loglevel error -y -framerate 30 -i build/motion/view%03d.png -vf scale=960:540:flags=neighbor -pix_fmt yuv420p -c:v libx264 -crf 15 -movflags +faststart build/motion/unwritten.mp4
