#!/bin/sh
# Clean-build srg.  The build driver's incremental link-set summary handling
# requires a clean build directory (see PORTING-REPORT.md), and the host target
# preset must be named explicitly so the OS runtime archive is linked.
# Usage: sh build.sh [extra.craft-flags]
set -e
cd "$(dirname "$0")"
CRAFT=../../compiler/build/craft
TARGET=linux-x86_64
case "$(uname -m)" in
  aarch64|arm64) TARGET=linux-aarch64 ;;
esac
rm -f *.crafti
rm -rf build
"$CRAFT" build --target "$TARGET" "$@" main.craft -o srg
echo "built srg"
