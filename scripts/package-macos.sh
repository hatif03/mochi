#!/bin/sh
# Pack the Apple Silicon download from release builds (run scripts/mac-build.sh first):
#   dist/Mochi.app                ad-hoc signed app bundle; models go to ~/Library/Application Support/Mochi
#   dist/Mochi-macos-arm64.dmg    drag Mochi to Applications
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
version=${1:-0.2.0}
dist="$root/dist"
app="$dist/Mochi.app"
rm -rf "$app" "$dist/dmg" "$dist/Mochi-macos-arm64.dmg"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
cp "$root/app/mochi" "$app/Contents/MacOS/mochi"
cp "$root/engine/mochi-engine" "$app/Contents/MacOS/mochi-engine"
chmod +x "$app/Contents/MacOS/mochi" "$app/Contents/MacOS/mochi-engine"
cp "$root/assets/icons/mochi.icns" "$app/Contents/Resources/mochi.icns"
cp "$root/LICENSE" "$root/NOTICE" "$app/Contents/Resources/"
cat > "$app/Contents/Info.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>CFBundleName</key><string>Mochi</string>
  <key>CFBundleDisplayName</key><string>Mochi</string>
  <key>CFBundleIdentifier</key><string>dev.mochi.app</string>
  <key>CFBundleExecutable</key><string>mochi</string>
  <key>CFBundleIconFile</key><string>mochi</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>CFBundleShortVersionString</key><string>$version</string>
  <key>CFBundleVersion</key><string>$version</string>
  <key>LSApplicationCategoryType</key><string>public.app-category.productivity</string>
  <key>NSHighResolutionCapable</key><true/>
  <key>NSMicrophoneUsageDescription</key><string>Mochi listens only while you hold your talk key, and turns your speech into text on this Mac.</string>
</dict>
</plist>
EOF
# Ad-hoc signature: no Apple Developer ID yet, so first launch needs Open Anyway (see docs/INSTALL.md).
codesign --force --deep --sign - "$app"
codesign --verify --deep --strict "$app"
mkdir -p "$dist/dmg"
cp -R "$app" "$dist/dmg/"
ln -s /Applications "$dist/dmg/Applications"
hdiutil create -quiet -volname Mochi -srcfolder "$dist/dmg" -ov -format UDZO "$dist/Mochi-macos-arm64.dmg"
rm -rf "$dist/dmg"
shasum -a 256 "$dist/Mochi-macos-arm64.dmg"
echo "packed $dist/Mochi-macos-arm64.dmg"
