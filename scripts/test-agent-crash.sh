#!/usr/bin/env bash
# Fatal-frame-error bridge + crash bundle (AF-009/AF-055).
# A broken world must yield an engine.error with report/repro paths, exit 0,
# and the repro scenario must reproduce the failure.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REQ="$(mktemp)"; OUT="$(mktemp)"; REPRO="$(mktemp)"
trap 'rm -f "$REQ" "$OUT" "$REPRO"' EXIT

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

REPORT="$(python3 - "$OUT" <<'PY'
import json, sys
for line in open(sys.argv[1]):
    line = line.strip()
    if not line: continue
    m = json.loads(line)
    if m.get("method") == "engine.error":
        print(m["params"].get("report", "")); break
PY
)"
if [ -z "$REPORT" ] || [ ! -f "$REPORT" ]; then
  echo "FAIL: crash report missing"; tail -5 "$OUT"; exit 1
fi
REPRO_PATH="${REPORT%.json}_repro.json"
[ -f "$REPRO_PATH" ] || { echo "FAIL: repro file missing"; exit 1; }

python3 - "$REPORT" "$REPRO_PATH" <<'PY'
import json, sys
report = json.load(open(sys.argv[1])); repro = json.load(open(sys.argv[2]))
assert report["schema_version"] == 1, "report schema"
assert report.get("commands"), "report has no commands"
assert "should have one entity" in report["message"], "message missing"
assert len(repro.get("steps", [])) >= 3, "repro steps missing"
print(f"crash bundle: {len(report['commands'])} commands, {len(repro['steps'])} repro steps")
PY

set +e
python3 "$ROOT/scripts/scenario-run.py" "$REPRO_PATH" >"$REPRO" 2>&1
repro_rc=$?
set -e
if [ "$repro_rc" -eq 0 ]; then
  echo "FAIL: repro scenario unexpectedly passed"; cat "$REPRO"; exit 1
fi
if ! grep -q "engine exited early" "$REPRO"; then
  echo "FAIL: repro did not reproduce the crash"; cat "$REPRO"; exit 1
fi
echo "PASS: engine.error + crash bundle; repro reproduces the failure"
