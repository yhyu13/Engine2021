#!/usr/bin/env bash
# Fatal-frame-error bridge (AF-009): a broken world must yield a JSON
# engine.error notification and a clean exit, not a SIGTRAP.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REQ="$(mktemp)"; OUT="$(mktemp)"
trap 'rm -f "$REQ" "$OUT"' EXIT

cat >"$REQ" <<'JSONL'
{"jsonrpc":"2.0","id":1,"method":"session.grant","params":{"tier":"destructive"}}
{"jsonrpc":"2.0","id":2,"method":"scene.delete","params":{"entity":1,"mode":"subtree"}}
{"jsonrpc":"2.0","id":3,"method":"time.step","params":{"frames":1}}
JSONL

cd "$ROOT/samples/demo"
set +e
timeout 120 ./run-linux.sh --agent <"$REQ" >"$OUT" 2>/dev/null
rc=$?
set -e
if [ "$rc" -ne 0 ]; then
  echo "FAIL: engine did not exit cleanly (rc=$rc)"; exit 1
fi
if ! grep -q '"method":"engine.error"' "$OUT"; then
  echo "FAIL: no engine.error notification"; tail -5 "$OUT"; exit 1
fi
if ! grep -q 'should have one entity' "$OUT"; then
  echo "FAIL: notification lacks the engine message"; exit 1
fi
echo "PASS: fatal frame error reported as engine.error and exited 0"
