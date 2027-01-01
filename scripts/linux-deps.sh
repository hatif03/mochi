#!/bin/sh
# Build tools for Mochi on Ubuntu 24.04, as root (sudo sh scripts/linux-deps.sh): the ui package's
# libraries, Clang 20 from Ubuntu, wgpu-native v29 in /usr/local, Blood 0.0.28 in /opt/blood.
# Downloads are checked against pinned or published SHA-256 sums.
set -eu
if [ "$(id -u)" -ne 0 ]; then echo "run as root: sudo sh $0" >&2; exit 1; fi
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq --no-install-recommends ca-certificates curl unzip pkg-config patchelf python3 \
  clang-20 lld-20 libwayland-dev libfreetype-dev libharfbuzz-dev libfontconfig-dev libxkbcommon-dev \
  libxcb1-dev libxcb-randr0-dev libdbus-1-dev mesa-vulkan-drivers >/dev/null
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"

wgpu=v29.0.1.1
curl -fsSL -o wgpu.zip "https://github.com/gfx-rs/wgpu-native/releases/download/$wgpu/wgpu-linux-x86_64-release.zip"
echo "95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a  wgpu.zip" | sha256sum -c -
unzip -q wgpu.zip -d wgpu
mkdir -p /usr/local/include/webgpu /usr/local/lib
cp wgpu/include/webgpu/webgpu.h wgpu/include/webgpu/wgpu.h /usr/local/include/webgpu/
cp wgpu/lib/libwgpu_native.so /usr/local/lib/
ldconfig

ver=0.0.28
base="https://github.com/anomalyco/blood/releases/download/v$ver"
curl -fsSL -o blood.tar.gz "$base/blood-$ver-linux-x86_64.tar.gz"
curl -fsSL -o SHA256SUMS.txt "$base/SHA256SUMS.txt"
sum=$(grep "  blood-$ver-linux-x86_64.tar.gz\$" SHA256SUMS.txt | cut -d' ' -f1)
[ -n "$sum" ] || { echo "no checksum for the Blood archive" >&2; exit 1; }
echo "$sum  blood.tar.gz" | sha256sum -c -
rm -rf /opt/blood
mkdir -p /opt/blood
tar -xzf blood.tar.gz -C /opt/blood
ln -sf /opt/blood/blood /usr/local/bin/blood
blood --version
/usr/lib/llvm-20/bin/clang --version | head -n 1
