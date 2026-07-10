#!/usr/bin/env bash

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
MASTER="$ROOT/ArtSource/Brand/evermaze-icon-master.png"
IOS="$ROOT/proj.ios_mac/ios/targets/ios/Images.xcassets/AppIcon.appiconset"
LAUNCH="$ROOT/proj.ios_mac/ios/targets/ios/Images.xcassets/LaunchMark.imageset"
ANDROID="$ROOT/proj.android/app/res"

if [[ ! -f "$MASTER" ]]; then
  echo "Brand master not found: $MASTER" >&2
  exit 1
fi
if ! command -v sips >/dev/null 2>&1; then
  echo "Brand generation requires macOS sips." >&2
  exit 1
fi

resize() {
  local size="$1"
  local output="$2"
  mkdir -p "$(dirname "$output")"
  sips -z "$size" "$size" "$MASTER" --out "$output" >/dev/null
}

resize 20 "$IOS/Icon-20.png"
resize 40 "$IOS/Icon-20@2x.png"
resize 60 "$IOS/Icon-20@3x.png"
resize 29 "$IOS/Icon-29.png"
resize 58 "$IOS/Icon-29@2x.png"
resize 87 "$IOS/Icon-29@3x.png"
resize 40 "$IOS/Icon-40.png"
resize 80 "$IOS/Icon-40@2x.png"
resize 120 "$IOS/Icon-40@3x.png"
resize 50 "$IOS/Icon-50.png"
resize 100 "$IOS/Icon-50@2x.png"
resize 57 "$IOS/Icon-57.png"
resize 114 "$IOS/Icon-57@2x.png"
resize 120 "$IOS/Icon-60@2x.png"
resize 180 "$IOS/Icon-60@3x.png"
resize 72 "$IOS/Icon-72.png"
resize 144 "$IOS/Icon-72@2x.png"
resize 76 "$IOS/Icon-76.png"
resize 152 "$IOS/Icon-76@2x.png"
resize 167 "$IOS/Icon-83.5@2x.png"
resize 1024 "$IOS/Icon-1024.png"

resize 256 "$LAUNCH/LaunchMark.png"
resize 512 "$LAUNCH/LaunchMark@2x.png"
resize 768 "$LAUNCH/LaunchMark@3x.png"
resize 1242 "$ROOT/proj.ios_mac/ios/targets/ios/LaunchScreenBackground.png"

resize 48 "$ANDROID/mipmap-mdpi/ic_launcher.png"
resize 72 "$ANDROID/mipmap-hdpi/ic_launcher.png"
resize 96 "$ANDROID/mipmap-xhdpi/ic_launcher.png"
resize 144 "$ANDROID/mipmap-xxhdpi/ic_launcher.png"
resize 192 "$ANDROID/mipmap-xxxhdpi/ic_launcher.png"

iconset="$(mktemp -d "${TMPDIR:-/tmp}/evermaze-iconset.XXXXXX")/Evermaze.iconset"
mkdir -p "$iconset"
trap 'rm -rf "$(dirname "$iconset")"' EXIT
resize 16 "$iconset/icon_16x16.png"
resize 32 "$iconset/icon_16x16@2x.png"
resize 32 "$iconset/icon_32x32.png"
resize 64 "$iconset/icon_32x32@2x.png"
resize 128 "$iconset/icon_128x128.png"
resize 256 "$iconset/icon_128x128@2x.png"
resize 256 "$iconset/icon_256x256.png"
resize 512 "$iconset/icon_256x256@2x.png"
resize 512 "$iconset/icon_512x512.png"
resize 1024 "$iconset/icon_512x512@2x.png"
python3 "$ROOT/tools/release/make_icns.py" \
  "$iconset" \
  "$ROOT/proj.ios_mac/mac/Icon.icns"

echo "Generated Evermaze iOS, Android, and macOS brand assets."
