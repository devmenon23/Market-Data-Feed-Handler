#!/usr/bin/env bash
# Configures, builds and tests one CMake preset. CI runs this same script.
# Usage: scripts/build_and_test.sh [preset]   (default: debug-sanitizers)
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."

preset="${1:-debug-sanitizers}"
cmake --preset "$preset"
cmake --build --preset "$preset" --parallel 4
ctest --preset "$preset"
