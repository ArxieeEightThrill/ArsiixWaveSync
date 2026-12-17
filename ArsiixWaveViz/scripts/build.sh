#!/usr/bin/env bash
# Build di macOS / Linux
set -e
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
