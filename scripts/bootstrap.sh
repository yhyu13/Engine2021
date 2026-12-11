#!/usr/bin/env bash
# One-command bootstrap: deps -> generate -> build -> doctor [-> smoke test] (AF-075).
# Usage: scripts/bootstrap.sh [--test]
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
"$ROOT/scripts/setup-linux.sh"
"$ROOT/scripts/build-linux.sh" debug
"$ROOT/scripts/doctor.sh"
if [ "${1:-}" = "--test" ]; then
  "$ROOT/scripts/test-agent.sh"
fi
echo "BOOTSTRAP: PASS"
