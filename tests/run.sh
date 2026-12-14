#!/usr/bin/env bash
# Build and run the portable launcher tests.  Uses a dummy ASI when the real
# Windows-built plugin is not present.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p dist
if [[ ! -f dist/GtaIVLoadingVI.asi ]]; then
    printf 'placeholder ASI for portable core tests\n' > dist/GtaIVLoadingVI.asi
fi
python3 tools/build_payload.py --asi dist/GtaIVLoadingVI.asi
g++ -std=c++17 -O2 -Wall -Wextra -Ilauncher/src \
    launcher/src/core.cpp tests/core_test.cpp -o dist/core_test
./dist/core_test dist/GtaIVLoadingVI-Payload.zip
