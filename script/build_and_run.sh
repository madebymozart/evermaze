#!/usr/bin/env bash

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CONFIGURATION="Debug"
SHOW_LOGS=0
TELEMETRY=0
VERIFY=0
BUILD_ONLY=0

usage() {
  echo "Usage: $0 [--debug|--release] [--logs] [--telemetry] [--verify] [--build-only]"
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --debug) CONFIGURATION="Debug" ;;
    --release) CONFIGURATION="Release" ;;
    --logs) SHOW_LOGS=1 ;;
    --telemetry) TELEMETRY=1 ;;
    --verify) VERIFY=1; BUILD_ONLY=1 ;;
    --build-only) BUILD_ONLY=1 ;;
    --help|-h) usage; exit 0 ;;
    *) echo "Unknown option: $1" >&2; usage >&2; exit 2 ;;
  esac
  shift
done

PINNED_VERSION="$(tr -d '[:space:]' < "$ROOT/.axmol-version")"

version_for_root() {
  local root="$1"
  local header="$root/core/axmolver.h.in"
  [[ -f "$header" ]] || return 1
  local major minor patch
  major="$(awk '/AX_VERSION_MAJOR/{print $3; exit}' "$header")"
  minor="$(awk '/AX_VERSION_MINOR/{print $3; exit}' "$header")"
  patch="$(awk '/AX_VERSION_PATCH/{print $3; exit}' "$header")"
  printf '%s.%s.%s' "$major" "$minor" "$patch"
}

find_ax_root() {
  local candidates=()
  [[ -n "${AX_ROOT:-}" ]] && candidates+=("$AX_ROOT")
  candidates+=(
    "$HOME/Library/Caches/com.mz3games.evermaze/Axmol/axmol-$PINNED_VERSION"
    "$HOME/.cache/evermaze/axmol/axmol-$PINNED_VERSION"
    "/private/tmp/axmol-$PINNED_VERSION"
  )
  local candidate
  for candidate in "${candidates[@]}"; do
    if [[ -d "$candidate" ]] && [[ "$(version_for_root "$candidate")" == "$PINNED_VERSION" ]]; then
      printf '%s' "$candidate"
      return 0
    fi
  done
  return 1
}

if ! AX_ROOT="$(find_ax_root)"; then
  echo "Axmol $PINNED_VERSION was not found outside the repository." >&2
  echo "Run: pwsh ./script/bootstrap_axmol.ps1" >&2
  exit 1
fi
export AX_ROOT

if [[ "$(version_for_root "$AX_ROOT")" != "$PINNED_VERSION" ]]; then
  echo "AX_ROOT does not match the pinned Axmol version $PINNED_VERSION." >&2
  exit 1
fi

if ! command -v pwsh >/dev/null 2>&1; then
  for portable_pwsh in \
    "$AX_ROOT/tools/external/powershell/pwsh" \
    "/private/tmp/pwsh-7.6.1/pwsh"
  do
    if [[ -x "$portable_pwsh" ]]; then
      export PATH="$(dirname "$portable_pwsh"):$PATH"
      break
    fi
  done
fi

if ! command -v pwsh >/dev/null 2>&1; then
  echo "PowerShell 7 is required by Axmol's CMake helpers." >&2
  echo "Install PowerShell, then rerun this command." >&2
  exit 1
fi

BUILD_DIR="$ROOT/build/macos"
TESTS="OFF"
if [[ "$VERIFY" -eq 1 ]]; then
  TESTS="ON"
fi
CMAKE_ARGS=(
  -S "$ROOT"
  -B "$BUILD_DIR"
  -G "Unix Makefiles"
  -DCMAKE_OSX_ARCHITECTURES=arm64
  -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0
  -D_AX_TESTS="$TESTS"
)

cmake "${CMAKE_ARGS[@]}"

if [[ "$VERIFY" -eq 1 ]]; then
  python3 "$ROOT/tools/campaign/validate_campaign.py"
  cmake --build "$BUILD_DIR" --config "$CONFIGURATION" --target Evermaze_test --parallel
  TEST_BINARY="$(find "$BUILD_DIR" -type f -path '*/Evermaze_test.app/Contents/MacOS/Evermaze_test' -print -quit)"
  if [[ -z "$TEST_BINARY" ]]; then
    TEST_BINARY="$(find "$BUILD_DIR" -type f -name Evermaze_test -perm +111 -print -quit)"
  fi
  [[ -n "$TEST_BINARY" ]] || { echo "Could not locate Evermaze_test." >&2; exit 1; }
  "$TEST_BINARY"
  exit 0
fi

pkill -x Evermaze 2>/dev/null || true
cmake --build "$BUILD_DIR" --config "$CONFIGURATION" --target Evermaze --parallel

if [[ "$BUILD_ONLY" -eq 1 ]]; then
  exit 0
fi

APP_BUNDLE="$(find "$BUILD_DIR" -type d -name Evermaze.app -print -quit)"
[[ -n "$APP_BUNDLE" ]] || { echo "Could not locate Evermaze.app." >&2; exit 1; }

if [[ "$TELEMETRY" -eq 1 ]]; then
  export EVERMAZE_TELEMETRY=1
fi

if [[ "$SHOW_LOGS" -eq 1 ]] || [[ "$TELEMETRY" -eq 1 ]]; then
  exec "$APP_BUNDLE/Contents/MacOS/Evermaze"
fi

open -n "$APP_BUNDLE"
