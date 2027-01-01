#!/bin/sh
# Build the Linux engine and app (after sudo sh scripts/linux-deps.sh).
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
export BLOOD_CC="${BLOOD_CC:-/usr/lib/llvm-20/bin/clang}"
command -v blood >/dev/null 2>&1 || { echo "blood is not on PATH: run scripts/linux-deps.sh" >&2; exit 1; }
cd "$root/engine"
blood check
blood test
blood build --release -o mochi-engine
cd "$root/app"
blood check
blood test
blood build --release -o mochi
# Without wgpu-native the build still succeeds, but the app can only run headless tests.
if grep -qa "built without the wgpu-native v29 renderer" mochi; then
  echo "app/mochi has no renderer: install wgpu-native v29 (scripts/linux-deps.sh)" >&2
  exit 1
fi
echo "built $root/engine/mochi-engine and $root/app/mochi"
