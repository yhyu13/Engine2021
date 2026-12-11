#!/usr/bin/env bash
# Snapshot -> patch -> hash verification (SC-002, AF-022/023/027).
# Phase 1 discovers an entity with Transform3DCom; phase 2 patches it and
# proves the hash changes exactly once and stays unchanged after a bad patch.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SNAP_REQ="$(mktemp)"; SNAP_OUT="$(mktemp)"; EDIT_REQ="$(mktemp)"; EDIT_OUT="$(mktemp)"; ERR="$(mktemp)"
trap 'rm -f "$SNAP_REQ" "$SNAP_OUT" "$EDIT_REQ" "$EDIT_OUT" "$ERR"' EXIT

cat >"$SNAP_REQ" <<'JSONL'
{"jsonrpc":"2.0","id":1,"method":"schema.components"}
{"jsonrpc":"2.0","id":2,"method":"scene.snapshot"}
{"jsonrpc":"2.0","id":3,"method":"engine.quit"}
JSONL

cd "$ROOT/samples/demo"
timeout 120 ./run-linux.sh --agent <"$SNAP_REQ" >"$SNAP_OUT" 2>"$ERR" || {
  echo "FAIL: snapshot phase exited non-zero"; tail -20 "$ERR"; exit 1
}

sleep 2
ENTITY_ID="$(python3 - "$SNAP_OUT" <<'PY'
import json, sys
replies = {}
for line in open(sys.argv[1]):
    line = line.strip()
    if line:
        m = json.loads(line); replies[m.get("id")] = m.get("result", {})
schema = replies.get(1, {}).get("components", [])
assert any(c.get("name") == "Transform3DCom" for c in schema), "schema missing Transform3DCom"
snap = replies.get(2, {})
ents = snap.get("entities", [])
assert ents, "empty snapshot"
for e in ents:
    if "Transform3DCom" in e.get("components", {}):
        print(e["id"]); break
else:
    raise SystemExit("no entity with Transform3DCom")
PY
)"

cat >"$EDIT_REQ" <<JSONL
{"jsonrpc":"2.0","id":1,"method":"scene.hash"}
{"jsonrpc":"2.0","id":2,"method":"scene.patch","params":{"ops":[{"entity":$ENTITY_ID,"component":"Transform3DCom","field":"position","value":[0,1,0]}]}}
{"jsonrpc":"2.0","id":3,"method":"scene.hash"}
{"jsonrpc":"2.0","id":4,"method":"scene.patch","params":{"ops":[{"entity":$ENTITY_ID,"component":"Transform3DCom","field":"position","value":"nope"}]}}
{"jsonrpc":"2.0","id":5,"method":"scene.hash"}
{"jsonrpc":"2.0","id":6,"method":"engine.quit"}
JSONL

timeout 120 ./run-linux.sh --agent <"$EDIT_REQ" >"$EDIT_OUT" 2>"$ERR" || {
  echo "FAIL: edit phase exited non-zero"; tail -20 "$ERR"; exit 1
}

python3 - "$EDIT_OUT" "$ENTITY_ID" <<'PY'
import json, sys
replies = {}
for line in open(sys.argv[1]):
    line = line.strip()
    if line:
        m = json.loads(line); replies[m.get("id")] = m
def need(cond, msg):
    if not cond:
        print("FAIL:", msg); sys.exit(1)
before = replies.get(1, {}).get("result", {}).get("hash")
patch = replies.get(2, {}).get("result", {})
after = replies.get(3, {}).get("result", {}).get("hash")
bad = replies.get(4, {}).get("error", {})
final = replies.get(5, {}).get("result", {}).get("hash")
need(patch.get("applied") == 1, "patch did not apply")
need(before and after and before != after, "hash did not change after patch")
need(bad.get("code") == "invalid_patch", "bad patch not rejected")
need(final == after, "failed patch changed the world")
print(f"PASS: patched entity {sys.argv[2]}, {before} -> {after}, atomic reject kept {final}")
PY
echo "PASS: snapshot/patch/hash (log: $ERR)"
