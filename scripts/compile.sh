#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
exec "${MINILANG_BIN:-$root/build/minilang}" compile "$@"
