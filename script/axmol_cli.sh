#!/usr/bin/env bash

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PINNED_VERSION="$(tr -d '[:space:]' < "$ROOT/.axmol-version")"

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
    if [[ -f "$candidate/core/axmolver.h.in" ]]; then
      local major minor patch
      major="$(awk '/AX_VERSION_MAJOR/{print $3; exit}' "$candidate/core/axmolver.h.in")"
      minor="$(awk '/AX_VERSION_MINOR/{print $3; exit}' "$candidate/core/axmolver.h.in")"
      patch="$(awk '/AX_VERSION_PATCH/{print $3; exit}' "$candidate/core/axmolver.h.in")"
      if [[ "$major.$minor.$patch" == "$PINNED_VERSION" ]]; then
        printf '%s' "$candidate"
        return 0
      fi
    fi
  done
  return 1
}

if ! AX_ROOT="$(find_ax_root)"; then
  echo "Axmol $PINNED_VERSION was not found. Run pwsh ./script/bootstrap_axmol.ps1." >&2
  exit 1
fi
export AX_ROOT

if ! command -v pwsh >/dev/null 2>&1; then
  for candidate in \
    "$AX_ROOT/tools/external/powershell/pwsh" \
    "/private/tmp/pwsh-7.6.1/pwsh"
  do
    if [[ -x "$candidate" ]]; then
      export PATH="$(dirname "$candidate"):$PATH"
      break
    fi
  done
fi
command -v pwsh >/dev/null 2>&1 || {
  echo "PowerShell 7 is required by Axmol." >&2
  exit 1
}

exec pwsh -NoProfile -File "$AX_ROOT/tools/cmdline/axmol.ps1" "$@"
