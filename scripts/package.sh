#!/usr/bin/env bash
# Build a relocatable Linux package of the Demo (AF-079).
# Usage: scripts/package.sh [debug|release] [--list]
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CFG="${1:-debug}"
LIST="${2:-}"
case "$CFG" in
  debug|Debug) BIN_DIR="$ROOT/samples/demo/bin/Debug"; NAME="debug" ;;
  release|Release) BIN_DIR="$ROOT/samples/demo/bin/Release"; NAME="release" ;;
  *) echo "unknown config $CFG" >&2; exit 1 ;;
esac
[ -x "$BIN_DIR/Demo" ] || { echo "build first: scripts/build-linux.sh $CFG" >&2; exit 1; }

DIST="$ROOT/dist"
STAGE="$DIST/Engine2021-Demo-linux-$NAME"
ARCHIVE="$STAGE.tar.gz"
rm -rf "$STAGE"
mkdir -p "$STAGE/lib"

cp "$BIN_DIR/Demo" "$STAGE/Demo"
cp -r "$BIN_DIR/asset" "$STAGE/asset"
cp -f "$BIN_DIR/engine-config.json" "$STAGE/" 2>/dev/null || true
cp -f "$BIN_DIR/imgui.ini" "$STAGE/" 2>/dev/null || true
cp -f "$ROOT/engine/vendors/assimp-linux/usr/lib/x86_64-linux-gnu/libassimp.so"* "$STAGE/lib/"
cp -f "$ROOT/engine/vendors/assimp-linux/usr/lib/x86_64-linux-gnu/libminizip.so"* "$STAGE/lib/"

cat >"$STAGE/run.sh" <<'RUN'
#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export LD_LIBRARY_PATH="$PWD/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec ./Demo "$@"
RUN
chmod +x "$STAGE/run.sh"

tar -czf "$ARCHIVE" -C "$DIST" "$(basename "$STAGE")"
SIZE=$(stat -c%s "$ARCHIVE")
SHA=$(sha256sum "$ARCHIVE" | cut -d' ' -f1)
echo "package: $ARCHIVE"
echo "size: $SIZE bytes"
echo "sha256: $SHA"

if [ "$LIST" = "--list" ]; then
  tar -tzf "$ARCHIVE"
fi
