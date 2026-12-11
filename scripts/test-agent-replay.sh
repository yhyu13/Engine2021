#!/usr/bin/env bash
# Record/replay test (AF-004/053). Exit 0 = PASS.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
exec python3 "$ROOT/scripts/test-replay.py"
