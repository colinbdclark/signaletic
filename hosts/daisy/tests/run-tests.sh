#!/bin/sh
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/build"

# Build the host Signals' unit tests natively and run them.
if [ ! -d "$BUILD_DIR" ]; then
    meson setup "$BUILD_DIR" "$SCRIPT_DIR"
fi

meson compile -C "$BUILD_DIR"
meson test -C "$BUILD_DIR" -v
