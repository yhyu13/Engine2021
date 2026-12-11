#!/usr/bin/env bash
# One-time Linux dependency setup for Engine2021.
# - extracts committed vendor/asset archives
# - installs a local Assimp 5.0.1 prefix (Ubuntu .deb extracted, no sudo needed)
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

if [ ! -d "$ROOT/engine/vendors" ]; then
  echo "[setup] extracting engine/vendors.zip"
  unzip -q "$ROOT/engine/vendors.zip" -d "$ROOT/engine/"
fi
if [ ! -d "$ROOT/engine/asset" ]; then
  echo "[setup] extracting engine/asset.zip"
  unzip -q "$ROOT/engine/asset.zip" -d "$ROOT/engine/"
fi

ASSIMP_PREFIX="$ROOT/engine/vendors/assimp-linux"
if [ ! -e "$ASSIMP_PREFIX/usr/lib/x86_64-linux-gnu/libminizip.so" ]; then
  echo "[setup] fetching local Assimp 5.0.1 (matches vendored headers)"
  TMP="$(mktemp -d)"
  ( cd "$TMP" && apt-get download libassimp5 libassimp-dev libminizip1 libminizip-dev >/dev/null )
  mkdir -p "$ASSIMP_PREFIX"
  for deb in "$TMP"/*.deb; do dpkg -x "$deb" "$ASSIMP_PREFIX"; done
  rm -rf "$TMP"
fi

echo "[setup] done"
