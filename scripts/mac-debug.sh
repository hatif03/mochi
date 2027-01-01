#!/bin/sh
# Run the Apple Silicon checks after scripts/mac-build.sh. Record numbers in docs/METRICS.md
# with the Mac model, chip, RAM, macOS version, Blood version, and Clang version.
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
engine="$root/engine/mochi-engine"
app="$root/app/mochi"
models="$root/models"
if [ ! -x "$engine" ] || [ ! -x "$app" ]; then
  echo "build first: $root/scripts/mac-build.sh" >&2
  exit 1
fi
echo "== machine =="
uname -a
sysctl -n machdep.cpu.brand_string 2>/dev/null || true
sysctl -n hw.memsize
sw_vers
blood --version
clang --version | head -n 1
echo "== fixtures =="
for pair in "en-ru-uk en" "en-ru-uk ru" "hi-mr-ur hi" "zh zh-Hans" "ja ja"; do
  set -- $pair
  pack=$1
  lang=$2
  wav="$root/fixtures/$lang.wav"
  if [ "$lang" = "zh-Hans" ]; then wav="$root/fixtures/zh-Hans.wav"; fi
  if [ -f "$models/$pack.tzf" ] && [ -f "$wav" ]; then
    echo "-- $lang --"
    "$engine" transcribe "$models/$pack.tzf" "$wav" --lang "$lang" --vad "$models/silero_vad.onnx" --time
    echo "-- $lang cpu --"
    "$engine" transcribe "$models/$pack.tzf" "$wav" --lang "$lang" --vad "$models/silero_vad.onnx" --cpu --time
  else
    echo "skip $lang (missing pack or wav)"
  fi
done
if [ -f "$root/fixtures/en.wav" ]; then
  echo "== dictate-file =="
  (cd "$root/app" && ./mochi dictate-file ../fixtures/en.wav)
fi
echo "Grant Microphone and Accessibility, then: cd $root/app && ./mochi"
echo "Hold Control+Option to talk. Esc cancels."
