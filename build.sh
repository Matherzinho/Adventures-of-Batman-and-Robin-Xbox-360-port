#!/usr/bin/env bash
# Compila o batman360.xex. / Builds batman360.xex.
# Uso / usage: ./build.sh       (B360 = pasta do setup.sh; XSDK = pasta do xsdk)
set -euo pipefail
B=${B360:-$HOME/b360}
XSDK=${XSDK:-$HOME/xsdk}
HERE=$(cd "$(dirname "$0")" && pwd)
[ -f "$B/pc/.b360-patched" ] && [ -f "$B/engine/.b360-patched" ] || { echo "rode ./setup.sh antes / run ./setup.sh first" >&2; exit 1; }
[ -f "$XSDK/cmake/xsdk.cmake" ] || { echo "xsdk nao encontrado em / not found at $XSDK" >&2; exit 1; }
cmake -S "$HERE/platform/xbox360" -B "$B/build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_TOOLCHAIN_FILE="$XSDK/cmake/xsdk.cmake" -DPC_ROOT="$B/pc" -DENGINE_ROOT="$B/engine"
ninja -C "$B/build"
echo "ok: $B/build/batman360.xex"
