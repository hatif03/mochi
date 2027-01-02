#!/bin/sh
# Pack the Linux download from release builds (run scripts/linux-build.sh first):
#   dist/mochi-linux-x64.tar.gz: the app, the engine, libwgpu_native.so, install.sh, menu entry, icon
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
dist="$root/dist"
pkg="$dist/mochi-linux-x64"
rm -rf "$pkg" "$dist/mochi-linux-x64.tar.gz"
mkdir -p "$pkg"
cp "$root/app/mochi" "$root/engine/mochi-engine" "$pkg/"
wgpu=$(ldd "$pkg/mochi" | awk '/libwgpu_native/ { print $3 }')
[ -n "$wgpu" ] && [ -f "$wgpu" ] || { echo "app/mochi does not link libwgpu_native.so" >&2; exit 1; }
cp "$wgpu" "$pkg/"
# Load libwgpu_native.so from beside the app, wherever it is installed.
patchelf --set-rpath '$ORIGIN' "$pkg/mochi"
cp "$root/assets/avatar/mochi.svg" "$pkg/mochi.svg"
cp "$root/LICENSE" "$root/NOTICE" "$pkg/"
cat > "$pkg/mochi.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Mochi
Comment=Talk, Mochi types
Exec="@EXEC@"
Icon=mochi
Terminal=false
Categories=Utility;Accessibility;
EOF
cat > "$pkg/install.sh" <<'EOF'
#!/bin/sh
# Installs Mochi for this user: the app in ~/.local/share/mochi (language packs go there too),
# the `mochi` command in ~/.local/bin, and the app menu entry. Needs no root.
set -eu
here=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
data="${XDG_DATA_HOME:-$HOME/.local/share}"
dest="$data/mochi"
mkdir -p "$dest" "$HOME/.local/bin" "$data/applications" "$data/icons/hicolor/scalable/apps"
# Unlink first: a running Mochi keeps its old files, and a new one starts on the new ones.
rm -f "$dest/mochi" "$dest/mochi-engine" "$dest/libwgpu_native.so"
cp "$here/mochi" "$here/mochi-engine" "$here/libwgpu_native.so" "$here/LICENSE" "$here/NOTICE" "$dest/"
chmod +x "$dest/mochi" "$dest/mochi-engine"
ln -sf "$dest/mochi" "$HOME/.local/bin/mochi"
sed "s|@EXEC@|$dest/mochi|" "$here/mochi.desktop" > "$data/applications/mochi.desktop"
cp "$here/mochi.svg" "$data/icons/hicolor/scalable/apps/mochi.svg"
echo "Mochi is installed. Open it from your app menu, or run: mochi"
if ! id -nG | tr ' ' '\n' | grep -qx input; then
  cat <<'NOTE'

The talk key and paste need two permissions, once (docs/INSTALL.md explains them):
  sudo usermod -aG input "$USER"
  echo 'KERNEL=="uinput", GROUP="input", MODE="0660", OPTIONS+="static_node=uinput"' | sudo tee /etc/udev/rules.d/60-mochi-uinput.rules
  sudo udevadm control --reload-rules && sudo udevadm trigger
Then log out and back in. For the clipboard: wl-clipboard on Wayland, xclip on X11.
NOTE
fi
EOF
chmod +x "$pkg/install.sh" "$pkg/mochi" "$pkg/mochi-engine"
tar -C "$dist" -czf "$dist/mochi-linux-x64.tar.gz" mochi-linux-x64
sha256sum "$dist/mochi-linux-x64.tar.gz"
echo "packed $dist/mochi-linux-x64.tar.gz"
