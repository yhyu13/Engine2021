#!/usr/bin/env bash
# Frame capture + pixel diff test (AF-065/049). Exit 0 = PASS.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REQ="$(mktemp)"; OUT="$(mktemp)"; ERR="$(mktemp)"
trap 'rm -f "$REQ" "$OUT" "$ERR"' EXIT

cat >"$REQ" <<'JSONL'
{"jsonrpc":"2.0","id":1,"method":"time.step","params":{"frames":1,"dt":0.0166667}}
{"jsonrpc":"2.0","id":2,"method":"frame.capture","params":{"path":"captures/test_a.png"}}
{"jsonrpc":"2.0","id":3,"method":"frame.compare","params":{"a":"captures/test_a.png","b":"captures/test_a.png"}}
{"jsonrpc":"2.0","id":4,"method":"scene.patch","params":{"ops":[{"entity":4,"component":"Transform3DCom","field":"position","value":[0,-10,0]}]}}
{"jsonrpc":"2.0","id":5,"method":"frame.capture","params":{"path":"captures/test_b.png"}}
{"jsonrpc":"2.0","id":6,"method":"frame.compare","params":{"a":"captures/test_a.png","b":"captures/test_b.png","tolerance":16}}
{"jsonrpc":"2.0","id":7,"method":"engine.quit"}
JSONL

cd "$ROOT/samples/demo"
rm -f bin/Debug/captures/test_a.png bin/Debug/captures/test_b.png
timeout 150 ./run-linux.sh --agent <"$REQ" >"$OUT" 2>"$ERR" || {
  echo "FAIL: capture run exited non-zero"; tail -20 "$ERR"; exit 1
}

python3 - "$OUT" <<'PY'
import json, sys
replies = {}
for line in open(sys.argv[1]):
    line = line.strip()
    if line:
        m = json.loads(line); replies[m.get("id")] = m
def need(cond, msg):
    if not cond:
        print("FAIL:", msg); sys.exit(1)

a = replies.get(2, {}).get("result", {})
b = replies.get(5, {}).get("result", {})
need(a.get("width", 0) > 0 and a.get("height", 0) > 0, "capture has size")
need(a.get("non_black_pixels", 0) > 0, "capture is not blank")
need(a.get("width") == b.get("width") and a.get("height") == b.get("height"),
     "capture sizes differ across frames")

same = replies.get(3, {}).get("result", {})
need(same.get("changed_pixels") == 0, "self-compare is not zero")
need(same.get("percent") == 0.0, "self-compare percent is not zero")

diff = replies.get(6, {}).get("result", {})
need(diff.get("changed_pixels", 0) > 0, "patched scene shows no diff")
need(diff.get("percent", 0) > 0.0, "diff percent is zero")
box = diff.get("bounding_box", {})
need(box.get("x1", -1) >= box.get("x0", 0), "invalid diff bounding box")
print(f"PASS: {a['width']}x{a['height']} capture, self=0%, "
      f"after patch={diff['changed_pixels']} px ({diff['percent']:.2f}%)")
PY
echo "PASS: frame capture/compare (log: $ERR)"
