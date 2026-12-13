#!/bin/bash
cd "$(dirname "$0")" || exit 1
if [ ! -x "./build/Interactive3DWorld" ]; then
    /opt/homebrew/bin/cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON && /opt/homebrew/bin/cmake --build build -j4
fi
./build/Interactive3DWorld
