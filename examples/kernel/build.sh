#!/bin/sh
# Build the Craft Linux-compatible x86_64 KVM / Firecracker kernel (vmlinux).
# 100% Craft + inline asm (no hand-written C or .S sources).
set -eu
cd "$(dirname "$0")"
ROOT=$(pwd)
REPO_ROOT=$(cd "$ROOT/../.." && pwd)

if [ -z "${CRAFT:-}" ]; then
    if [ -x "$REPO_ROOT/compiler/build/release/craft" ]; then
        CRAFT="$REPO_ROOT/compiler/build/release/craft"
    else
        CRAFT="$REPO_ROOT/compiler/build/craft"
    fi
fi
if [ ! -x "$CRAFT" ]; then
    echo "build.sh: missing craft at $CRAFT (run: make -C compiler release)" >&2
    exit 2
fi

CC="${CC:-cc}"
LD="${LD:-ld}"
BUILD="$ROOT/build"
SCI="$BUILD/sci"
mkdir -p "$BUILD/c" "$BUILD/obj" "$SCI"

UNITS="boot serial cpu mem virtio_blk virtio_9p virtio_net ext2 initramfs net vfs elf proc syscall main"

# Freestanding kernel C99 flags (no libc, no red zone, no SSE/FPU in kernel, high-half mcmodel)
KCFLAGS="-std=c99 -ffreestanding -fno-pic -fno-pie -fno-stack-protector \
         -mno-red-zone -mno-mmx -mno-sse -mno-sse2 -mcmodel=kernel \
         -O2 -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable \
         -Wno-unknown-pragmas -Wno-psabi -Wno-pointer-sign \
         -I$REPO_ROOT/compiler/runtime -I$REPO_ROOT/compiler/runtime/include"

OBJS=""
for u in $UNITS; do
    src="$ROOT/src/${u}.craft"
    [ -f "$src" ] || continue
    cfile="$BUILD/c/${u}.c"
    ofile="$BUILD/obj/${u}.o"
    echo "  CRAFT  src/${u}.craft"
    (cd "$ROOT/src" && "$CRAFT" compile --freestanding --target linux-x86_64 \
        --cc "$CC" -I . --sci-dir "$SCI" --no-cache \
        --emit-only --out-dir "$BUILD/c" "${u}.craft")
    echo "  CC     build/c/${u}.c"
    $CC $KCFLAGS -c "$cfile" -o "$ofile"
    OBJS="$OBJS $ofile"
done

echo "  LD     build/vmlinux"
$LD -m elf_x86_64 -nostdlib -z max-page-size=0x1000 -T "$ROOT/kernel.ld" \
    $OBJS -o "$BUILD/vmlinux"

echo "Built $BUILD/vmlinux ($(stat -c%s "$BUILD/vmlinux") bytes)"
