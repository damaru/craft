#!/bin/sh
# Build and run the dynamic SafeC example.
set -e
cd "$(dirname "$0")"
SAFEC=../../compiler/build/safec
TARGET=linux-x86_64
case "$(uname -m)" in
  aarch64|arm64) TARGET=linux-aarch64 ;;
esac
rm -rf build
"$SAFEC" build --target "$TARGET" --gc-binding=boehm main.sc -o dynamic-demo
./dynamic-demo
