#!/usr/bin/env bash
# Stable scene serialization (AF-096). Exit 0 = PASS.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
exec python3 "$ROOT/scripts/test-snapshot-stable.py"
