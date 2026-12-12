#!/usr/bin/env bash
# Strict bounds failure must surface as an actionable engine.error (AF-089).
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REQ="$(mktemp)"; OUT="$(mktemp)"
trap 'rm -f "$REQ" "$OUT"' EXIT
cat >"$REQ" <<'JSONL'
{"jsonrpc":"2.0","id":1,"method":"scene.patch","params":{"ops":[{"entity":4,"component":"Transform3DCom","field":"scale","value":[0,0,0]}]}}
{"jsonrpc":"2.0","id":2,"method":"scene.bounds","params":{"entity":4,"strict":true}}
JSONL
cd "$ROOT/samples/demo"
set +e
timeout 120 ./run-linux.sh --agent <"$REQ" >"$OUT" 2>/dev/null
rc=$?
set -e
[ "$rc" -eq 0 ] || { echo "FAIL: engine did not exit cleanly (rc=$rc)"; exit 1; }
grep -q '"method":"engine.error"' "$OUT" || { echo "FAIL: no engine.error"; exit 1; }
grep -q 'Bounds check failed' "$OUT" || { echo "FAIL: no bounds message"; exit 1; }
echo "PASS: strict bounds raised an actionable engine.error"
