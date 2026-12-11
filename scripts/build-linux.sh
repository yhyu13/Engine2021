#!/usr/bin/env bash
# Build Engine2021 + the Demo sample on Linux (gmake2, OpenGL backend).
# Usage: scripts/build-linux.sh [debug|release]
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CFG="${1:-debug}"

"$ROOT/scripts/setup-linux.sh"
cd "$ROOT/samples/demo"
./generate-project.sh
make -j"$(nproc)" config="$CFG"

case "$CFG" in
  debug|Debug) OUT="$ROOT/samples/demo/bin/Debug/Demo" ;;
  release|Release) OUT="$ROOT/samples/demo/bin/Release/Demo" ;;
  *) OUT="$ROOT/samples/demo/bin/$CFG/Demo" ;;
esac
[ -x "$OUT" ] || { echo "ERROR: expected binary not found: $OUT" >&2; exit 1; }
echo "BUILD OK: $OUT"
