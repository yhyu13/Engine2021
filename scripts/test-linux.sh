#!/usr/bin/env bash
# Smoke-test the Linux build: boot the Demo, load assets, render frames.
# Pass criteria: process survives the window (no early exit / crash) and logs
# no engine exception. Exit 124 from `timeout` is the expected success signal.
# Usage: scripts/test-linux.sh [seconds]   (default 45)
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SECS="${1:-45}"
LOG="${TMPDIR:-/tmp}/engine2021-test.log"

"$ROOT/scripts/build-linux.sh" debug >/dev/null

cd "$ROOT/samples/demo"
set +e
timeout "$SECS" ./run-linux.sh >"$LOG" 2>&1
rc=$?
set -e

if [ "$rc" -ne 124 ]; then
  echo "FAIL: Demo exited before the ${SECS}s window (rc=$rc)"; tail -40 "$LOG"; exit 1
fi
if grep -qE "Engine exception|Segmentation fault|Assertion failed" "$LOG"; then
  echo "FAIL: errors in runtime log"; grep -E "Engine exception|Segmentation fault|Assertion failed" "$LOG" | head -5; exit 1
fi
if ! grep -q "OpenGL Info" "$LOG"; then
  echo "FAIL: renderer never initialised"; tail -20 "$LOG"; exit 1
fi

echo "PASS: Demo ran ${SECS}s without crashes (log: $LOG)"
