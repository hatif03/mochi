#!/usr/bin/env sh
# Validate an avatar definition with the bundled Open Bot Avatar engine.
# validate.sh <file.json|-> [--strict] [--svg out.svg] [--color #hex] [--state s] [--mood m] [--time s]
set -eu
here=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
engine="$here/../engine/scripts/avatar-validate.ts"
if [ ! -f "$engine" ]; then
  echo "error: bundled avatar engine not found at $engine" >&2
  exit 2
fi
exec node "$engine" "$@"
