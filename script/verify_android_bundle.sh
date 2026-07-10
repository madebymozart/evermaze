#!/usr/bin/env bash

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUNDLETOOL_VERSION="1.18.3"
BUNDLETOOL_SHA256="a099cfa1543f55593bc2ed16a70a7c67fe54b1747bb7301f37fdfd6d91028e29"
CACHE_ROOT="${EVERMAZE_TOOLS_CACHE:-${XDG_CACHE_HOME:-$HOME/.cache}/evermaze}"
BUNDLETOOL="$CACHE_ROOT/bundletool/bundletool-all-$BUNDLETOOL_VERSION.jar"

if [[ $# -ne 1 ]]; then
  echo "Usage: $0 <release.aab>" >&2
  exit 2
fi

BUNDLE="$1"
if [[ ! -f "$BUNDLE" ]]; then
  echo "Bundle not found: $BUNDLE" >&2
  exit 1
fi

mkdir -p "$(dirname "$BUNDLETOOL")"
if [[ ! -f "$BUNDLETOOL" ]]; then
  curl -L --fail --silent --show-error \
    -o "$BUNDLETOOL" \
    "https://github.com/google/bundletool/releases/download/$BUNDLETOOL_VERSION/bundletool-all-$BUNDLETOOL_VERSION.jar"
fi

actual_sha="$(shasum -a 256 "$BUNDLETOOL" | awk '{print $1}')"
if [[ "$actual_sha" != "$BUNDLETOOL_SHA256" ]]; then
  echo "bundletool checksum mismatch: expected $BUNDLETOOL_SHA256, got $actual_sha" >&2
  exit 1
fi

config="$(java -jar "$BUNDLETOOL" dump config --bundle="$BUNDLE")"
if ! grep -q 'PAGE_ALIGNMENT_16K' <<<"$config"; then
  echo "Bundle does not request PAGE_ALIGNMENT_16K." >&2
  exit 1
fi

work="$(mktemp -d "${TMPDIR:-/tmp}/evermaze-bundle.XXXXXX")"
trap 'rm -rf "$work"' EXIT

java -jar "$BUNDLETOOL" build-apks \
  --bundle="$BUNDLE" \
  --output="$work/Evermaze.apks" \
  --mode=universal \
  --overwrite
unzip -q "$work/Evermaze.apks" universal.apk -d "$work"

python3 "$ROOT/tools/release/verify_android_16k.py" "$work/universal.apk"

sdk_root="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"
zipalign="${ZIPALIGN:-$sdk_root/build-tools/36.0.0/zipalign}"
aapt2="${AAPT2:-$sdk_root/build-tools/36.0.0/aapt2}"
if [[ ! -x "$zipalign" ]]; then
  echo "zipalign 36.0.0 not found; set ANDROID_SDK_ROOT or ZIPALIGN." >&2
  exit 1
fi
"$zipalign" -c -P 16 4 "$work/universal.apk"

if [[ ! -x "$aapt2" ]]; then
  echo "aapt2 36.0.0 not found; set ANDROID_SDK_ROOT or AAPT2." >&2
  exit 1
fi
badging="$("$aapt2" dump badging "$work/universal.apk")"
grep -q "package: name='com.mz3games.evermaze'" <<<"$badging"
grep -q "minSdkVersion:'26'" <<<"$badging"
grep -q "targetSdkVersion:'36'" <<<"$badging"
grep -q "application-label:'Evermaze'" <<<"$badging"
grep -q "uses-permission: name='android.permission.VIBRATE'" <<<"$badging"
if grep -qE "android.permission.(INTERNET|ACCESS_NETWORK_STATE)" <<<"$badging"; then
  echo "Installable APK unexpectedly requests network permissions." >&2
  exit 1
fi

echo "Verified PAGE_ALIGNMENT_16K, identity, permissions, and the Play-style universal APK."
