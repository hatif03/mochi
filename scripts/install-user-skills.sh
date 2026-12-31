#!/usr/bin/env sh
# Copy the three skills into user-level directories used by coding agents.
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
src="$root/.agents/skills"
for dest_root in \
  "$HOME/.agents/skills" \
  "$HOME/.claude/skills" \
  "$HOME/.cursor/skills" \
  "$HOME/.codex/skills" \
  "$HOME/.devin/skills"
do
  mkdir -p "$dest_root"
  for name in generate-avatar blood tinyasr; do
    rm -rf "$dest_root/$name"
    cp -R "$src/$name" "$dest_root/$name"
    echo "installed $dest_root/$name"
  done
done
