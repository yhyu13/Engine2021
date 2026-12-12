#!/usr/bin/env bash
# Run the available Linux/GL CI cells and write a JSON summary (AF-060/AF-078
# partial: no Windows or Vulkan cells).
set -uo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$ROOT/ci-matrix.json"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

run_cell() {
  local name="$1"; shift
  local start end status duration
  start=$(date +%s)
  if "$@" >"$TMP/$name.log" 2>&1; then status="pass"; else status="fail"; fi
  end=$(date +%s)
  duration=$((end - start))
  echo "$name,$status,$duration" >>"$TMP/results.csv"
  echo "[$status] $name (${duration}s)"
}

run_cell debug-build "$ROOT/scripts/build-linux.sh" debug
run_cell debug-tooling "$ROOT/scripts/test-tooling.sh"
run_cell debug-contract "$ROOT/scripts/test-agent.sh"
run_cell debug-smoke python3 "$ROOT/scripts/scenario-run.py" "$ROOT/specs/001-deterministic-agent-loop/scenarios/smoke.json"
run_cell release-build bash -c "cd '$ROOT/samples/demo' && make -j6 config=release"
run_cell release-smoke "$ROOT/scripts/test-release.sh"

python3 - "$TMP/results.csv" "$OUT" <<'PY'
import json, sys
cells = []
with open(sys.argv[1]) as f:
    for line in f:
        name, status, duration = line.strip().split(",")
        cells.append({"cell": name, "status": status, "seconds": int(duration)})
report = {"ok": all(c["status"] == "pass" for c in cells), "cells": cells}
json.dump(report, open(sys.argv[2], "w"), indent=2)
print(f"CI matrix: {'PASS' if report['ok'] else 'FAIL'} -> {sys.argv[2]}")
sys.exit(0 if report["ok"] else 1)
PY
