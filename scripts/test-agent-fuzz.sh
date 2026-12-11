#!/usr/bin/env bash
# Fuzz scene.patch through the agent protocol (AF-054). Exit 0 = PASS.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
exec python3 "$ROOT/scripts/fuzz-agent.py" --cases 40
