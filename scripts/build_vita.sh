#!/bin/bash
# Genera build/vita/SOUNDEDGEVIDEO.vpk
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd); export FFMPEG_VITA=${FFMPEG_VITA:-$HERE/deps/vlib}
export VITASDK=${VITASDK:-/usr/local/vitasdk}; export PATH=$VITASDK/bin:$PATH
cmake -S "$HERE/plugin" -B "$HERE/build/plugin"; cmake --build "$HERE/build/plugin"
cmake -S "$HERE" -B "$HERE/build/vita" -DCMAKE_BUILD_TYPE=Release
make -C "$HERE/build/vita" -j"$(nproc)"
