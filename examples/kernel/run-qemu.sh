#!/bin/sh
# Boot the Craft kernel under QEMU microvm (with KVM when available).
set -eu
cd "$(dirname "$0")"
ROOT=$(pwd)
BUILD="$ROOT/build"

[ -f "$BUILD/vmlinux" ] || sh "$ROOT/build.sh"

KVM_FLAG=""
if [ "${USE_KVM:-1}" = "1" ] && [ -r /dev/kvm ] && [ -w /dev/kvm ]; then
    KVM_FLAG="-enable-kvm"
fi

DRIVE_ARGS=""
if [ -f "$BUILD/rootfs.ext2" ]; then
    DRIVE_ARGS="-drive id=root,file=$BUILD/rootfs.ext2,format=raw,if=none -device virtio-blk-device,drive=root"
fi

exec qemu-system-x86_64 \
    -M microvm,isa-serial=on,rtc=off \
    $KVM_FLAG \
    -m "${MEM_MB:-128}M" \
    -no-reboot \
    -nographic \
    -serial mon:stdio \
    -kernel "$BUILD/vmlinux" \
    $DRIVE_ARGS \
    -append "console=ttyS0 root=/dev/vda"
