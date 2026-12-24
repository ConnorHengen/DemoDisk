#!/bin/bash
set -eu
cd "$(dirname "$0")"
if [ ! -d ../FeudalIce ]; then
  git clone --depth 1 https://github.com/ConnorHengen/FeudalIce.git ../FeudalIce
fi
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DFEUDAL_ICE_SOURCE="$PWD/../FeudalIce"
cmake --build build --parallel
