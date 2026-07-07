#!/usr/bin/env bash
set -e
export PATH=/ucrt64/bin:$PATH

cd "$(dirname "$0")"
rm -rf build
mkdir build
cd build

cmake .. -G Ninja -DCMAKE_BUILD_TYPE=Release
ninja -j$(nproc)
