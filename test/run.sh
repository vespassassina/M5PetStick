#!/bin/bash
cd "$(dirname "$0")/.." && c++ -std=c++17 -Wall -Wextra -Werror test/test.cpp core/*.cpp -o test/t && test/t
