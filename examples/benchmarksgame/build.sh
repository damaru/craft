#!/bin/sh
# Build every C and Craft benchmark into examples/benchmarksgame/build/.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO=$(CDPATH= cd -- "$ROOT/../.." && pwd)
CC=${CC:-cc}
CRAFT=${CRAFT:-$REPO/compiler/build/craft}
TARGET=${TARGET:-linux-x86_64}

case "$(uname -m)" in
  aarch64|arm64) [ "$TARGET" = linux-x86_64 ] && TARGET=linux-aarch64 ;;
esac

if [ ! -x "$CRAFT" ]; then
  echo "error: Craft compiler not found at $CRAFT (run make -C compiler)" >&2
  exit 1
fi

OUT="$ROOT/build"
rm -rf "$OUT/craft-obj"
mkdir -p "$OUT/c" "$OUT/craft" "$OUT/craft-obj"

for src in "$ROOT"/c/*.c; do
  name=$(basename "$src" .c)
  echo "cc  $name"
  "$CC" -O2 -std=c11 -Wall -Wextra -Wpedantic "$src" -lm -o "$OUT/c/$name"
done

for src in "$ROOT"/craft/*.craft; do
  name=$(basename "$src" .craft)
  [ "$name" = bench_util ] && continue
  echo "craft $name"
  mkdir -p "$OUT/craft-obj/$name"
  "$CRAFT" build --target "$TARGET" --release \
    --build-dir "$OUT/craft-obj/$name" --sci-dir "$OUT/craft-obj/$name" \
    "$src" -o "$OUT/craft/$name"
done

echo "built into $OUT"
