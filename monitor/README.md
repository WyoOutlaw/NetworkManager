# nm-monitor dev kit

This repository contains a small C++/CMake tool that watches NetworkManager device events and reports state and IP address changes.

## Prerequisites

- CMake 3.20+
- A C++23-capable compiler
- The NetworkManager development package (`libnm`) and `pkg-config`
- Optional: a Yocto SDK environment setup script if you are cross-compiling

## Quick start

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -- -j"$(nproc)"
sudo ./build/nm-monitor
```

If your environment provides a toolchain file through `CMAKE_TOOLCHAIN_FILE`, the build step will pick it up automatically.

## VS Code workflow

The workspace includes ready-to-use tasks and a debug configuration:

- Run Build Task (`Ctrl+Shift+B`) to configure and build.
- Use the Run and Debug panel to launch the built binary.
- The helper script at `scripts/dev.sh` can also be used from the terminal.

## Helper script

```bash
./scripts/dev.sh build
./scripts/dev.sh run
./scripts/dev.sh clean
```
