#!/usr/bin/env bash
# Contract test for Wave 1 agent tools (handshake, tools.list, step, status, quit).
# Requires a built Demo and an X display. Exit 0 = PASS.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$(mktemp)"
REQ="$(mktemp)"
ERR="$(mktemp)"
trap 'rm -f "$OUT" "$REQ" "$ERR"' EXIT

cat >"$REQ" <<'JSONL'
{"jsonrpc":"2.0","id":1,"method":"session.handshake"}
{"jsonrpc":"2.0","id":2,"method":"tools.list"}
{"jsonrpc":"2.0","id":3,"method":"time.step","params":{"frames":3,"dt":0.0166667}}
{"jsonrpc":"2.0","id":4,"method":"engine.status"}
{"jsonrpc":"2.0","id":5,"method":"scene.hash"}
{"jsonrpc":"2.0","id":6,"method":"nope.missing"}
{"jsonrpc":"2.0","id":7,"method":"time.pause","params":{"idempotency_key":"dup"}}
{"jsonrpc":"2.0","id":8,"method":"time.pause","params":{"idempotency_key":"dup"}}
{"jsonrpc":"2.0","id":9,"method":"journal.query","params":{"since":0}}
{"jsonrpc":"2.0","id":10,"method":"engine.quit"}
JSONL

cd "$ROOT/samples/demo"
timeout 120 ./run-linux.sh --agent <"$REQ" >"$OUT" 2>"$ERR" || {
  echo "FAIL: agent process exited non-zero"; tail -20 "$ERR"; exit 1
}

python3 - "$OUT" <<'PY'
import json, sys

replies = {}
for line in open(sys.argv[1]):
    line = line.strip()
    if not line:
        continue
    msg = json.loads(line)
    replies[msg.get("id")] = msg

def need(cond, text):
    if not cond:
        print("FAIL:", text)
        sys.exit(1)

hs = replies.get(1, {}).get("result", {})
need(hs.get("schema_version") == 1, "handshake schema_version")
need("protocol_version" in hs, "handshake protocol_version")

tools = replies.get(2, {}).get("result", {}).get("tools", [])
need(len(tools) >= 6, f"tools.list returned {len(tools)} tools")
need(all("input_schema" in t for t in tools), "every tool has input_schema")

step = replies.get(3, {}).get("result", {})
need(step.get("frames") == 3, f"step reported frames={step.get('frames')}")
need(step.get("frame") >= 3, "step advanced frame counter")

status = replies.get(4, {}).get("result", {})
need(status.get("paused") is True, "engine paused after step")

hash_result = replies.get(5, {}).get("result", {})
need(hash_result.get("entities", 0) > 0, "scene.hash has entities")
need(str(hash_result.get("hash", "")).startswith("0x"), "scene.hash digest format")

err = replies.get(6, {}).get("error", {})
need(err.get("code") == "not_implemented", "unknown method error code")
need(bool(err.get("hint")), "unknown method has a hint")
need(bool(err.get("doc")), "unknown method has a doc anchor")

need(replies.get(8, {}).get("result", {}).get("replayed") is True, "idempotent replay flagged")
journal = replies.get(9, {}).get("result", {})
need(len(journal.get("entries", [])) >= 1, "journal has entries")
need(journal.get("next_cursor", 0) >= 1, "journal cursor advanced")
need(replies.get(10, {}).get("result") is True, "quit acknowledged")
print(f"PASS: {len(tools)} tools, step={step.get('frames')} frames, "
      f"hash={hash_result.get('hash')}, journal={len(journal.get('entries', []))}")
PY

echo "PASS: agent contract (log: $ERR)"
