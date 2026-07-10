#!/usr/bin/env bash

set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

exec "$ROOT/script/axmol_cli.sh" build \
  -p ios \
  -a arm64 \
  -sdk simulator \
  -minsdk 15.0 \
  -d "$ROOT" \
  -t Evermaze \
  -O3
