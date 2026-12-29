#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$SCRIPT_DIR/.."

# ensure build directory exists 
rm -rf build

cmake --preset linux-clang -S "$PROJECT_DIR"

echo Build Complete; Open build/linux-clang
