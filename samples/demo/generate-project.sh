#!/usr/bin/env bash
# Generate Linux gmake2 makefiles for the Demo sample.
set -euo pipefail
cd "$(dirname "$0")"
premake5 --file=premake-linux.lua gmake2 "$@"
echo "Generated Makefiles. Build with: make -j\$(nproc) config=debug"
