#!/usr/bin/env bash
# Build and emit machine-readable diagnostics (AF-077).
# Usage: scripts/build-json.sh [debug|release] [jobs]
set -uo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CFG="${1:-debug}"
JOBS="${2:-4}"
LOG="$(mktemp)"
OUT="$ROOT/build-errors.json"
trap 'rm -f "$LOG"' EXIT

cd "$ROOT/samples/demo"
make -j"$JOBS" config="$CFG" >"$LOG" 2>&1
rc=$?

python3 - "$LOG" "$OUT" "$rc" "$CFG" <<'PY'
import json, re, sys
log_path, out_path, rc, cfg = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4]
pattern = re.compile(r"^(.*?):(\d+):(\d+):\s+(fatal error|error|warning):\s+(.*)$")
errors, warnings = [], 0
for line in open(log_path, errors="replace"):
    m = pattern.match(line.rstrip("\n"))
    if not m:
        continue
    file, line_no, col, kind, message = m.groups()
    if kind == "warning":
        warnings += 1
        continue
    errors.append({"file": file, "line": int(line_no), "column": int(col),
                   "severity": kind, "message": message})
report = {"success": rc == 0, "configuration": cfg, "errors": errors,
          "warning_count": warnings}
with open(out_path, "w") as f:
    json.dump(report, f, indent=2)
print(f"BUILD {'OK' if rc == 0 else 'FAILED'}: {len(errors)} errors, {warnings} warnings -> {out_path}")
if errors:
    for e in errors[:10]:
        print(f"  {e['file']}:{e['line']}:{e['column']}: {e['message']}")
PY

if [ "$rc" -ne 0 ]; then
  echo "last log lines:"
  tail -20 "$LOG"
  exit "$rc"
fi
