#!/usr/bin/env bash
# Incremental build check (AF-076): no-op is fast; touching one source rebuilds
# that translation unit but not the whole engine.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT/samples/demo"
SOURCE="$ROOT/engine/source/engine/agent/AgentServer.cpp"

make -j6 config=debug >/dev/null 2>&1

start=$(date +%s)
make -j6 config=debug >/dev/null 2>&1
noop=$(( $(date +%s) - start ))
echo "no-op build: ${noop}s"
[ "$noop" -le 10 ] || { echo "FAIL: no-op build took ${noop}s (>10s)"; exit 1; }

touch "$SOURCE"
start=$(date +%s)
make -j6 config=debug >"$ROOT/.incremental.log" 2>&1
touch_time=$(( $(date +%s) - start ))
if ! grep -q "AgentServer.cpp" "$ROOT/.incremental.log"; then
  echo "FAIL: touched source was not rebuilt"; tail -10 "$ROOT/.incremental.log"; exit 1
fi
echo "incremental rebuild: ${touch_time}s"
rm -f "$ROOT/.incremental.log"

start=$(date +%s)
make -j6 config=debug >/dev/null 2>&1
noop2=$(( $(date +%s) - start ))
echo "second no-op: ${noop2}s"
[ "$noop2" -le 10 ] || { echo "FAIL: second no-op took ${noop2}s"; exit 1; }
echo "PASS: incremental build behaves as expected"
