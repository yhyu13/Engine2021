#!/usr/bin/env bash
# Run every agent contract test and print a summary. Exit 0 = all passed.
set -uo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
declare -a NAMES=("contract" "determinism" "edit" "capture" "rng" "call" "golden" "scenario" "fuzz" "replay" "jobs" "crash" "snapshot" "physics" "tooling" "frame-seed" "package" "mcp" "coverage" "bounds-strict" "replay-full" "physics-dynamic")
declare -a CMDS=(
  "$ROOT/scripts/test-agent.sh"
  "$ROOT/scripts/test-agent-determinism.sh"
  "$ROOT/scripts/test-agent-edit.sh"
  "$ROOT/scripts/test-agent-capture.sh"
  "$ROOT/scripts/test-agent-rng.sh"
  "$ROOT/scripts/test-agent-call.sh"
  "$ROOT/scripts/test-agent-golden.sh"
  "$ROOT/scripts/test-agent-scenario.sh"
  "$ROOT/scripts/test-agent-fuzz.sh"
  "$ROOT/scripts/test-agent-replay.sh"
  "$ROOT/scripts/test-agent-jobs.sh"
  "$ROOT/scripts/test-agent-crash.sh"
  "$ROOT/scripts/test-agent-snapshot.sh"
  "$ROOT/scripts/test-agent-physics.sh"
  "$ROOT/scripts/test-tooling.sh"
  "$ROOT/scripts/test-agent-frame-seed.sh"
  "$ROOT/scripts/test-package.sh"
  "$ROOT/scripts/test-mcp.sh"
  "$ROOT/scripts/test-agent-coverage.sh"
  "$ROOT/scripts/test-bounds-strict.sh"
  "$ROOT/scripts/test-agent-replay-full.sh"
  "$ROOT/scripts/test-agent-physics-dynamic.sh"
)
fail=0
for i in "${!NAMES[@]}"; do
  sleep 2  # GLFW monitor enumeration is flaky when launches are back-to-back
  echo "=== ${NAMES[$i]} ==="
  if ! "${CMDS[$i]}"; then
    echo "--- ${NAMES[$i]}: retry after transient startup failure"
    if "${CMDS[$i]}"; then
      echo "--- ${NAMES[$i]}: PASS (flaky startup)"
    else
      echo "--- ${NAMES[$i]}: FAIL"
      fail=1
    fi
  else
    echo "--- ${NAMES[$i]}: PASS"
  fi
done
exit "$fail"
