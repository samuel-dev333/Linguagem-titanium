#!/bin/sh
# Shell integration uses the stable Titanium CLI interface.
set -eu
TITC="${TITC:-titc}"
if [ "$#" -lt 2 ]; then
  echo "usage: titanium.sh check|build|emit-ir|emit-asm source.ti [args...]" >&2
  exit 2
fi
command=$1
shift
exec "$TITC" "$command" "$@"
