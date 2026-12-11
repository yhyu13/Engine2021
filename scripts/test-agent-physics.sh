#!/usr/bin/env bash
# Fixed-step determinism (AF-052). Exit 0 = PASS.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
exec python3 "$ROOT/scripts/test-physics-determinism.py"
