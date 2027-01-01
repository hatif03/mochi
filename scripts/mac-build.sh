#!/bin/sh
# Build the Apple Silicon engine and app. The teammate then runs and debugs.
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
if ! command -v blood >/dev/null 2>&1; then
  echo "blood is not on PATH. Install Blood 0.0.28 for macos-arm64 first." >&2
  exit 1
fi
if [ "$(uname -s)" != "Darwin" ] || [ "$(uname -m)" != "arm64" ]; then
  echo "This script is for Apple Silicon macOS." >&2
  exit 1
fi
cp "$root/engine/metal_bridge.m" "$root/app/metal_bridge.m"
cp "$root/engine/metal_bridge.h" "$root/app/metal_bridge.h"
cd "$root/engine"
blood check
blood build --release -o mochi-engine
cd "$root/app"
blood check
blood test
blood build --release -o mochi
echo "built $root/engine/mochi-engine and $root/app/mochi"
echo "next: $root/scripts/mac-debug.sh"
