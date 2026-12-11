#!/usr/bin/env bash
# Stage runtime assets next to the binary and launch the Demo sample.
set -euo pipefail
SAMPLE_DIR="$(cd "$(dirname "$0")" && pwd)"
ROOT_DIR="$(cd "$SAMPLE_DIR/../.." && pwd)"
cd "$SAMPLE_DIR"
BIN="bin/Debug"
CONFIG="${CONFIG:-Debug}"
BIN="bin/$CONFIG"

[ -x "$BIN/Demo" ] || { echo "Build first: ./generate-project.sh && make -j\$(nproc) config=$(echo "$CONFIG" | tr '[:upper:]' '[:lower:]')"; exit 1; }

cp -f application/engine-config.json "$BIN/" 2>/dev/null || cp -f ../../engine-config.json "$BIN/" 2>/dev/null || true
cp -f application/imgui.ini "$BIN/" 2>/dev/null || true

if [ ! -d "$BIN/asset" ]; then
  mkdir -p "$BIN/asset"
  python3 - "$BIN" <<'PY'
import sys, zipfile, pathlib
out = pathlib.Path(sys.argv[1])
for z in [pathlib.Path("../../engine/asset.zip"), pathlib.Path("application/asset.zip")]:
    if z.exists():
        with zipfile.ZipFile(z) as zf:
            zf.extractall(out)
PY
fi

cd "$BIN"
# Assimp/minizip from the local prefix; DT_RUNPATH is not transitive.
export LD_LIBRARY_PATH="$ROOT_DIR/engine/vendors/assimp-linux/usr/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec ./Demo "$@"
