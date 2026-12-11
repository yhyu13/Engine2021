#!/usr/bin/env bash
# CLI shim test (AF-001): one tool call without an MCP client. Exit 0 = PASS.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$(mktemp)"
trap 'rm -f "$OUT"' EXIT

"$ROOT/scripts/engine-call.sh" scene.hash >"$OUT"

python3 - "$OUT" <<'PY'
import json, sys
line = [l for l in open(sys.argv[1]) if l.strip()][-1]
reply = json.loads(line)
result = reply.get("result", {})
def need(cond, msg):
    if not cond:
        print("FAIL:", msg); sys.exit(1)
need(reply.get("id") == 1, "reply id")
need(result.get("entities", 0) > 0, "no entities")
need(str(result.get("hash", "")).startswith("0x"), "missing hash")
print(f"PASS: engine-call returned {result['hash']} ({result['entities']} entities)")
PY
