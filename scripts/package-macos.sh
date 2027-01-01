#!/bin/sh
# Pack a downloadable Apple Silicon folder. Run on a Mac after scripts/mac-build.sh.
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
out="$root/dist/mochi-macos-arm64"
rm -rf "$out"
mkdir -p "$out/models" "$out/assets/avatar"
cp "$root/app/mochi" "$out/mochi"
cp "$root/engine/mochi-engine" "$out/mochi-engine"
cp "$root/LICENSE" "$root/NOTICE" "$out/"
cp "$root/assets/avatar/mochi.json" "$root/assets/avatar/mochi.svg" "$out/assets/avatar/"
cp "$root/docs/INSTALL.md" "$out/INSTALL.md"
chmod +x "$out/mochi" "$out/mochi-engine"
cat > "$out/Start Mochi.command" <<'EOF'
#!/bin/sh
cd "$(dirname "$0")"
xattr -cr . 2>/dev/null || true
./mochi
EOF
chmod +x "$out/Start Mochi.command"
mkdir -p "$root/dist"
tar -C "$root/dist" -czf "$root/dist/mochi-macos-arm64.tar.gz" mochi-macos-arm64
if command -v shasum >/dev/null 2>&1; then
  shasum -a 256 "$root/dist/mochi-macos-arm64.tar.gz"
fi
echo "packed $root/dist/mochi-macos-arm64.tar.gz"
