#!/usr/bin/env bash
# Per-frame seed determinism (AF-073). Exit 0 = PASS.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
exec python3 "$ROOT/scripts/test-frame-seed.py"
