#!/usr/bin/env bash
# CLI shim over the agent protocol: boot, run one tool, exit.
# Usage: scripts/engine-call.sh <tool> ['<json-params>']
#   scripts/engine-call.sh scene.hash
#   scripts/engine-call.sh time.step '{"frames":2}'
#   scripts/engine-call.sh scene.patch '{"ops":[...]}'
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
METHOD="${1:?usage: engine-call.sh <tool> [json-params]}"
PARAMS="${2:-{\}}"

REQ="$(python3 - "$METHOD" "$PARAMS" <<'PY'
import json, sys
method, params = sys.argv[1], json.loads(sys.argv[2])
print(json.dumps({"jsonrpc": "2.0", "id": 1, "method": method, "params": params}))
PY
)"

cd "$ROOT/samples/demo"
ERR="$(mktemp)"; OUT="$(mktemp)"
trap 'rm -f "$ERR" "$OUT"' EXIT
QUIT='{"jsonrpc":"2.0","id":2,"method":"engine.quit"}'
if ! printf '%s\n' "$REQ" "$QUIT" | timeout 150 ./run-linux.sh --agent >"$OUT" 2>"$ERR"; then
  echo "engine-call failed; last log lines:" >&2
  tail -20 "$ERR" >&2
  exit 1
fi
python3 - "$OUT" <<'PY'
import json, sys
for line in open(sys.argv[1]):
    line = line.strip()
    if not line:
        continue
    msg = json.loads(line)
    if msg.get("id") == 1:
        print(line)
        sys.exit(0)
print("engine-call: no reply for request id 1", file=sys.stderr)
sys.exit(1)
PY
