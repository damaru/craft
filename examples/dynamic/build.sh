#!/bin/sh
# Build and run the dynamic Craft example.
set -e
cd "$(dirname "$0")"
CRAFT=../../compiler/build/craft
TARGET=linux-x86_64
case "$(uname -m)" in
  aarch64|arm64) TARGET=linux-aarch64 ;;
esac
rm -rf build
"$CRAFT" build --target "$TARGET" --gc-binding=boehm main.craft -o dynamic-demo
./dynamic-demo
