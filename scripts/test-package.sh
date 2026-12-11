#!/usr/bin/env bash
# Package test (AF-079): build a tar.gz, extract outside the repo, run it.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

"$ROOT/scripts/package.sh" debug >"$TMP/pkg.log"
ARCHIVE="$ROOT/dist/Engine2021-Demo-linux-debug.tar.gz"
[ -f "$ARCHIVE" ] || { echo "FAIL: archive missing"; exit 1; }

mkdir -p "$TMP/out"
tar -xzf "$ARCHIVE" -C "$TMP/out"
APP="$TMP/out/Engine2021-Demo-linux-debug"
cat >"$TMP/req.jsonl" <<'JSONL'
{"jsonrpc":"2.0","id":1,"method":"session.handshake"}
{"jsonrpc":"2.0","id":2,"method":"scene.hash"}
{"jsonrpc":"2.0","id":3,"method":"engine.quit"}
JSONL
cd "$APP"
DISPLAY="${DISPLAY:-:1}" timeout 150 ./run.sh --agent <"$TMP/req.jsonl" >"$TMP/out.jsonl" 2>"$TMP/err.log" || {
  echo "FAIL: packaged app exited non-zero"; tail -10 "$TMP/err.log"; exit 1
}
python3 - "$TMP/out.jsonl" <<'PY'
import json, sys
replies = {}
for line in open(sys.argv[1]):
    line = line.strip()
    if line:
        m = json.loads(line); replies[m.get("id")] = m.get("result")
assert replies.get(1, {}).get("capabilities"), "handshake missing"
assert replies.get(2, {}).get("entities", 0) > 0, "hash missing"
assert replies.get(3) is True, "quit missing"
print(f"PASS: packaged app ran outside the repo ({replies[2]['entities']} entities)")
PY
