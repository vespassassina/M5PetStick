#!/bin/bash
set -e
cd "$(dirname "$0")/.." && mkdir -p sim/out
c++ -std=c++17 -Wall -Werror sim/sim.cpp core/*.cpp -o sim/sim && sim/sim && python3 sim/png.py
