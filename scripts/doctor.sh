#!/usr/bin/env bash
# Environment doctor (AF-084): checks everything the Linux build/agent loop needs.
set -uo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
fail=0

check() {
  local name="$1"; shift
  if "$@" >/dev/null 2>&1; then
    echo "PASS  $name"
  else
    echo "FAIL  $name  ->  $*"
    fail=1
  fi
}

check "premake5" bash -c 'command -v premake5'
check "g++" bash -c 'command -v g++'
check "make" bash -c 'command -v make'
check "unzip" bash -c 'command -v unzip'
check "python3" bash -c 'command -v python3'
check "premake version" premake5 --version
check "vendors extracted" test -d "$ROOT/engine/vendors"
check "assets extracted" test -d "$ROOT/engine/asset"
check "assimp library" test -e "$ROOT/engine/vendors/assimp-linux/usr/lib/x86_64-linux-gnu/libassimp.so"
check "minizip library" test -e "$ROOT/engine/vendors/assimp-linux/usr/lib/x86_64-linux-gnu/libminizip.so"
check "X display" python3 - <<'PY'
import ctypes, os, sys
d = os.environ.get("DISPLAY")
if not d: sys.exit(1)
x = ctypes.CDLL("libX11.so.6")
x.XOpenDisplay.restype = ctypes.c_void_p
sys.exit(0 if x.XOpenDisplay(d.encode()) else 1)
PY
check "built demo" test -x "$ROOT/samples/demo/bin/Debug/Demo"

if [ "$fail" -ne 0 ]; then
  echo "DOCTOR: FAIL (run scripts/setup-linux.sh or install the missing items)"
  exit 1
fi
echo "DOCTOR: PASS"
