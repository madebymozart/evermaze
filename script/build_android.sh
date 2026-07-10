#!/usr/bin/env bash

set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_MODE="Debug"
AAB=0

while [[ $# -gt 0 ]]; do
  case "$1" in
    --debug) BUILD_MODE="Debug" ;;
    --release) BUILD_MODE="Release" ;;
    --aab) AAB=1 ;;
    --help|-h)
      echo "Usage: $0 [--debug|--release] [--aab]"
      exit 0
      ;;
    *) echo "Unknown option: $1" >&2; exit 2 ;;
  esac
  shift
done

OPTIMIZATION="-O0"
if [[ "$BUILD_MODE" == "Release" ]]; then
  OPTIMIZATION="-O3"
fi

ARGS=(
  build
  -p android
  -a arm64
  -d "$ROOT"
  "$OPTIMIZATION"
)
if [[ "$AAB" -eq 1 ]]; then
  ARGS+=(-aab)
fi

exec "$ROOT/script/axmol_cli.sh" "${ARGS[@]}"
