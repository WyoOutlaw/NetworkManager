#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build"

case "${1:-build}" in
  build)
    echo "Configuring build directory..."
    if [ -n "${CMAKE_TOOLCHAIN_FILE:-}" ]; then
      cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Debug -DCMAKE_TOOLCHAIN_FILE="$CMAKE_TOOLCHAIN_FILE"
    else
      cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Debug
    fi

    echo "Building project..."
    cmake --build "$BUILD_DIR" -- -j"$(nproc)"
    ;;
  run)
    if [ ! -x "$BUILD_DIR/nm-monitor" ]; then
      echo "Binary not built yet. Running build first..."
      "$ROOT_DIR/scripts/dev.sh" build
    fi
    sudo "$BUILD_DIR/nm-monitor"
    ;;
  clean)
    rm -rf "$BUILD_DIR"
    ;;
  *)
    echo "Usage: $0 {build|run|clean}"
    exit 1
    ;;
esac
