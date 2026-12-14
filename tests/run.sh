#!/usr/bin/env bash
# Build and run the portable launcher tests.  Uses placeholder ASI and DLLs
# when the real Windows-built binaries are not present.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p dist/prereq
if [[ ! -f dist/GtaIVLoadingVI.asi ]]; then
    printf 'placeholder ASI for portable core tests\n' > dist/GtaIVLoadingVI.asi
fi
if [[ ! -f dist/prereq/ViceHook.dll ]]; then
    printf 'MZ placeholder ViceHook.dll for portable core tests\n' > dist/prereq/ViceHook.dll
fi
if [[ ! -f dist/prereq/xinput1_4.dll ]]; then
    printf 'MZ placeholder xinput1_4.dll for portable core tests\n' > dist/prereq/xinput1_4.dll
fi
python3 tools/build_payload.py --asi dist/GtaIVLoadingVI.asi --prereq-dir dist/prereq
g++ -std=c++17 -O2 -Wall -Wextra -Ilauncher/src \
    launcher/src/core.cpp tests/core_test.cpp -o dist/core_test
./dist/core_test dist/GtaIVLoadingVI-Payload.zip
