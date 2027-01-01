set -e
clang++ -O2 -std=c++20 -Isrc -Ibuild/_deps/sdl3-src/include build/fast/reel.cpp build/libunwritten_{game,core}.a build/_deps/sdl3-build/libSDL3.a -ldl -pthread -o build/fast/reel
for part in {0..5}; do
SDL_VIDEODRIVER=dummy build/fast/reel "$part" > "build/fast/$part.rgba" &
done
wait
for part in {0..5}; do test "$(stat -c %s build/fast/$part.rgba)" = 74649600; done
ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgba -video_size 480x270 -framerate 144 -i 'concat:build/fast/0.rgba|build/fast/1.rgba|build/fast/2.rgba|build/fast/3.rgba|build/fast/4.rgba|build/fast/5.rgba' -vf scale=960:540:flags=neighbor -c:v libx264 -preset veryfast -crf 14 -pix_fmt yuv420p -movflags +faststart ~/Videos/Unwritten-144fps.mp4
ffmpeg -y -loglevel error -i ~/Videos/Unwritten-144fps.mp4 -vf fps=60 -c:v libx264 -crf 15 -pix_fmt yuv420p -movflags +faststart ~/Videos/Unwritten-60fps.mp4
