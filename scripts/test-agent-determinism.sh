#!/usr/bin/env bash
# Cross-process determinism check (AF-033/085, SC-001).
# Boots the Demo twice, hashes the world at boot and after a 3-frame step,
# and requires identical digests. Exit 0 = PASS.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REQ="$(mktemp)"
OUT1="$(mktemp)"
OUT2="$(mktemp)"
ERR="$(mktemp)"
trap 'rm -f "$REQ" "$OUT1" "$OUT2" "$ERR"' EXIT

cat >"$REQ" <<'JSONL'
{"jsonrpc":"2.0","id":1,"method":"scene.hash"}
{"jsonrpc":"2.0","id":2,"method":"time.step","params":{"frames":3,"dt":0.0166667}}
{"jsonrpc":"2.0","id":3,"method":"scene.hash"}
{"jsonrpc":"2.0","id":4,"method":"engine.quit"}
JSONL

cd "$ROOT/samples/demo"
extract() {
  python3 - "$1" <<'PY'
import json, sys
replies = {}
for line in open(sys.argv[1]):
    line = line.strip()
    if not line: continue
    m = json.loads(line); replies[m.get("id")] = m.get("result", {})
print(json.dumps({
    "boot": replies.get(1, {}).get("hash"),
    "after": replies.get(3, {}).get("hash"),
    "entities": replies.get(1, {}).get("entities"),
}))
PY
}

for n in 1 2; do
  out_var="OUT$n"
  timeout 120 ./run-linux.sh --agent <"$REQ" >"${!out_var}" 2>"$ERR" || {
    echo "FAIL: run $n exited non-zero"; tail -20 "$ERR"; exit 1
  }
  sleep 2  # let GLFW/X tear down before the next process
done

A="$(extract "$OUT1")"
B="$(extract "$OUT2")"

python3 - "$A" "$B" <<'PY'
import json, sys
a = json.loads(sys.argv[1]); b = json.loads(sys.argv[2])
def need(cond, msg):
    if not cond:
        print("FAIL:", msg); sys.exit(1)
need(a["entities"] and a["entities"] > 0, "no entities hashed")
need(a["boot"] == b["boot"], f"boot hash differs: {a['boot']} vs {b['boot']}")
need(a["after"] == b["after"], f"post-step hash differs: {a['after']} vs {b['after']}")
need(a["boot"] == a["after"], "hash changed without a mutation")
print(f"PASS: identical hashes across two processes ({a['entities']} entities, {a['boot']})")
PY
echo "PASS: determinism (log: $ERR)"
