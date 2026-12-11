#!/usr/bin/env bash
# Named RNG stream reproducibility (AF-008). Exit 0 = PASS.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REQ="$(mktemp)"; OUT="$(mktemp)"; ERR="$(mktemp)"
trap 'rm -f "$REQ" "$OUT" "$ERR"' EXIT

cat >"$REQ" <<'JSONL'
{"jsonrpc":"2.0","id":1,"method":"rng.seed","params":{"stream":"world","seed":42}}
{"jsonrpc":"2.0","id":2,"method":"rng.draw","params":{"stream":"world","count":4}}
{"jsonrpc":"2.0","id":3,"method":"rng.seed","params":{"stream":"world","seed":42}}
{"jsonrpc":"2.0","id":4,"method":"rng.draw","params":{"stream":"world","count":4}}
{"jsonrpc":"2.0","id":5,"method":"rng.seed","params":{"stream":"world","seed":43}}
{"jsonrpc":"2.0","id":6,"method":"rng.draw","params":{"stream":"world","count":4}}
{"jsonrpc":"2.0","id":7,"method":"engine.quit"}
JSONL

cd "$ROOT/samples/demo"
timeout 120 ./run-linux.sh --agent <"$REQ" >"$OUT" 2>"$ERR" || {
  echo "FAIL: rng run exited non-zero"; tail -20 "$ERR"; exit 1
}

python3 - "$OUT" <<'PY'
import json, sys
replies = {}
for line in open(sys.argv[1]):
    line = line.strip()
    if line:
        m = json.loads(line); replies[m.get("id")] = m.get("result", {})
def need(cond, msg):
    if not cond:
        print("FAIL:", msg); sys.exit(1)
a = replies.get(2, {}).get("values")
b = replies.get(4, {}).get("values")
c = replies.get(6, {}).get("values")
need(a and len(a) == 4, "first draw failed")
need(a == b, "same seed did not reproduce the same sequence")
need(a != c, "different seed produced the same sequence")
print(f"PASS: seed 42 reproduced {len(a)} draws; seed 43 differs")
PY
echo "PASS: RNG streams (log: $ERR)"
