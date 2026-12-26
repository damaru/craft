#!/bin/sh
# End-to-end KVM/QEMU microvm test for the Craft Linux-compatible kernel.
# 1. Builds vmlinux (100% Craft + inline asm)
# 2. Compiles static Linux x86_64 userland binaries (/init, /bin/child)
# 3. Creates an ext2 disk image (with /hello.txt, /init, /bin/child) + initramfs
# 4. Boots under QEMU microvm (PVH + virtio-mmio virtio-blk) and verifies output
# 5. Verifies host-side persistence of /created.txt written by guest into ext2!
set -eu
cd "$(dirname "$0")"
ROOT=$(pwd)
BUILD="$ROOT/build"
CC="${CC:-cc}"

sh "$ROOT/build.sh"

mkdir -p "$BUILD/rootfs/bin"
echo "  CC     user/init_test.c -> rootfs/init"
$CC -static -nostdlib -fno-builtin -fno-stack-protector -fno-pie -no-pie -O2 -Wall -Wextra \
    "$ROOT/user/init_test.c" -o "$BUILD/rootfs/init"

echo "  CC     user/child_exec.c -> rootfs/bin/child"
$CC -static -nostdlib -fno-builtin -fno-stack-protector -fno-pie -no-pie -O2 -Wall -Wextra \
    "$ROOT/user/child_exec.c" -o "$BUILD/rootfs/bin/child"

printf 'hello from host ext2\n' > "$BUILD/rootfs/hello.txt"

echo "  MKFS   build/rootfs.ext2 (4 MiB)"
rm -f "$BUILD/rootfs.ext2"
dd if=/dev/zero of="$BUILD/rootfs.ext2" bs=1M count=4 status=none
mke2fs -q -t ext2 -b 1024 -d "$BUILD/rootfs" "$BUILD/rootfs.ext2"

echo "  CPIO   build/initramfs.cpio"
(cd "$BUILD/rootfs" && find . | cpio -o -H newc --quiet > "$BUILD/initramfs.cpio")

echo "  BOOT   qemu-system-x86_64 -M microvm (virtio-mmio ext2)"
rm -f "$BUILD/boot.log"
KVM_FLAG=""
if [ "${USE_KVM:-1}" = "1" ] && [ -r /dev/kvm ] && [ -w /dev/kvm ]; then
    # Verify KVM ioctl is actually permitted (e.g., outside restricted sandboxes)
    if qemu-system-x86_64 -M microvm -enable-kvm -display none -monitor none -S -qmp null >/dev/null 2>&1 & then
        _qp=$!; sleep 0.1; kill $_qp 2>/dev/null || true; wait $_qp 2>/dev/null || true
    fi
fi

timeout 15 qemu-system-x86_64 \
    -M microvm,isa-serial=on,rtc=off \
    $KVM_FLAG \
    -m 128M \
    -no-reboot \
    -display none \
    -serial file:"$BUILD/boot.log" \
    -monitor none \
    -kernel "$BUILD/vmlinux" \
    -drive id=root,file="$BUILD/rootfs.ext2",format=raw,if=none \
    -device virtio-blk-device,drive=root \
    -append "console=ttyS0 root=/dev/vda" \
    >/dev/null 2>&1 || true

cat "$BUILD/boot.log"

if ! grep -q "ALL_KERNEL_TESTS_PASSED" "$BUILD/boot.log"; then
    echo "FAIL: did not see ALL_KERNEL_TESTS_PASSED in boot log" >&2
    exit 1
fi

# Verify host-side ext2 persistence of /created.txt written by guest!
if command -v debugfs >/dev/null 2>&1; then
    PERSISTED=$(debugfs -R "cat /created.txt" "$BUILD/rootfs.ext2" 2>/dev/null || true)
    if [ "$PERSISTED" = "written-by-craft-guest" ]; then
        echo "PASS: host verified /created.txt persisted on ext2 image: '$PERSISTED'"
    else
        echo "FAIL: /created.txt not persisted properly (got '$PERSISTED')" >&2
        exit 1
    fi
fi

echo "=== ALL CRAFT KERNEL TESTS PASSED ==="
