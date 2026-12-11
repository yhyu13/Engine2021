#!/usr/bin/env bash
# Run all JSON scenarios (AF-050/051). Exit 0 = all PASS.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DIR="$ROOT/specs/001-deterministic-agent-loop/scenarios"
fail=0
for scenario in "$DIR"/*.json; do
  sleep 2
  if ! python3 "$ROOT/scripts/scenario-run.py" "$scenario"; then fail=1; fi
done
exit "$fail"
