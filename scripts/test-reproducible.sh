#!/usr/bin/env bash
# Reproducible release build check (AF-082): two clean builds must match.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT/samples/demo"
./generate-project.sh >/dev/null
make -j6 config=release >/tmp/repro-build-a.log 2>&1
H1=$(sha256sum bin/Release/Demo | cut -d' ' -f1)
make clean >/dev/null 2>&1
make -j6 config=release >/tmp/repro-build-b.log 2>&1
H2=$(sha256sum bin/Release/Demo | cut -d' ' -f1)
echo "build A: $H1"
echo "build B: $H2"
[ "$H1" = "$H2" ] || { echo "FAIL: release binaries differ"; exit 1; }
echo "PASS: release builds are byte-identical"
