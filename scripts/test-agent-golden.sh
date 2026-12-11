#!/usr/bin/env bash
# Golden-frame baseline (AF-048, same-machine).
# First run creates the baseline; later runs fail above GOLDEN_THRESHOLD percent.
# Usage: scripts/test-agent-golden.sh [--update]
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BASELINE="$ROOT/DOC/linux/golden/frame.png"
THRESHOLD="${GOLDEN_THRESHOLD:-6.0}"
REQ="$(mktemp)"; OUT="$(mktemp)"; ERR="$(mktemp)"
trap 'rm -f "$REQ" "$OUT" "$ERR"' EXIT

cat >"$REQ" <<'JSONL'
{"jsonrpc":"2.0","id":1,"method":"time.step","params":{"frames":1,"dt":0.0166667}}
{"jsonrpc":"2.0","id":2,"method":"frame.capture","params":{"path":"captures/golden_current.png"}}
{"jsonrpc":"2.0","id":3,"method":"engine.quit"}
JSONL

cd "$ROOT/samples/demo"
timeout 150 ./run-linux.sh --agent <"$REQ" >"$OUT" 2>"$ERR" || {
  echo "FAIL: capture run exited non-zero"; tail -20 "$ERR"; exit 1
}
CURRENT="$ROOT/samples/demo/bin/Debug/captures/golden_current.png"
[ -s "$CURRENT" ] || { echo "FAIL: capture missing"; exit 1; }

if [ "${1:-}" = "--update" ] || [ ! -f "$BASELINE" ]; then
  mkdir -p "$(dirname "$BASELINE")"
  cp "$CURRENT" "$BASELINE"
  echo "PASS: baseline written to $BASELINE"
  exit 0
fi

python3 - "$BASELINE" "$CURRENT" "$THRESHOLD" <<'PY'
import sys
from PIL import Image, ImageChops
baseline, current, threshold = sys.argv[1], sys.argv[2], float(sys.argv[3])
a = Image.open(baseline).convert("RGB")
b = Image.open(current).convert("RGB")
if a.size != b.size:
    print(f"FAIL: size changed {a.size} -> {b.size}"); sys.exit(1)
diff = ImageChops.difference(a, b)
pixels = list(diff.getdata())
changed = sum(1 for p in pixels if max(p) > 8)
percent = 100.0 * changed / len(pixels)
print(f"golden diff: {changed} px ({percent:.2f}%), threshold {threshold:.2f}%")
if percent > threshold:
    print("FAIL: frame differs from baseline"); sys.exit(1)
print("PASS: frame matches baseline")
PY
