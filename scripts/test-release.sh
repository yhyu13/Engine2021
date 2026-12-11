#!/usr/bin/env bash
# Release build + agent smoke test (AF-060/AF-078 partial).
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT/samples/demo"
make -j6 config=release >/dev/null 2>&1
[ -x bin/Release/Demo ] || { echo "FAIL: release binary missing"; exit 1; }

REQ="$(mktemp)"; OUT="$(mktemp)"; ERR="$(mktemp)"
trap 'rm -f "$REQ" "$OUT" "$ERR"' EXIT
cat >"$REQ" <<'JSONL'
{"jsonrpc":"2.0","id":1,"method":"session.handshake"}
{"jsonrpc":"2.0","id":2,"method":"scene.hash"}
{"jsonrpc":"2.0","id":3,"method":"time.step","params":{"frames":2}}
{"jsonrpc":"2.0","id":4,"method":"engine.quit"}
JSONL
CONFIG=Release timeout 180 ./run-linux.sh --agent <"$REQ" >"$OUT" 2>"$ERR" || {
  echo "FAIL: release app exited non-zero"; tail -10 "$ERR"; exit 1
}
python3 - "$OUT" <<'PY'
import json, sys
replies = {}
for line in open(sys.argv[1]):
    line = line.strip()
    if line:
        m = json.loads(line); replies[m.get("id")] = m.get("result")
assert replies.get(1, {}).get("capabilities"), "handshake"
assert replies.get(2, {}).get("entities") == 57, replies.get(2)
assert replies.get(3, {}).get("frames") == 2, replies.get(3)
print("PASS: release build handshake/hash/step/quit")
PY
