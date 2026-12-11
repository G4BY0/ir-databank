#!/usr/bin/env bash
# Builds and runs the host tests (storage + IR encoders) with the system C++ compiler.
#   bash firmware/test/host/run.sh
set -euo pipefail
cd "$(dirname "$0")"
OUT="${TMPDIR:-/tmp}/ir-databank-host-tests"
"${CXX:-g++}" -std=gnu++17 -Wall -Wextra -DESP32 -Imocks -I../../include \
  test_main.cpp ../../src/Storage/IrFile.cpp ../../src/Infrared.cxx ../../src/Universal.cpp -o "$OUT"
"$OUT"
