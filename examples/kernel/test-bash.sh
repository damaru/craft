#!/bin/sh
# Pack host dynamically-linked /usr/bin/bash (+ glibc + coreutils) into an ext2 image
# and boot it on the Craft Linux-compatible microVM kernel!
set -eu
cd "$(dirname "$0")"
ROOT=$(pwd)
BUILD="$ROOT/build"
BASHROOT="$BUILD/bashroot"

sh "$ROOT/build.sh"

rm -rf "$BASHROOT"
mkdir -p "$BASHROOT/usr/bin" "$BASHROOT/usr/lib" "$BASHROOT/lib64" "$BASHROOT/lib" "$BASHROOT/bin" "$BASHROOT/etc" "$BASHROOT/tmp"

copy_bin_and_libs() {
    bin="$1"
    [ -x "$bin" ] || return 0
    cp -L "$bin" "$BASHROOT/usr/bin/$(basename "$bin")"
    for lib in $(ldd "$bin" 2>/dev/null | awk '/=> \// {print $3} /^\t\// {print $1}'); do
        case "$lib" in
          /lib64/*) cp -L "$lib" "$BASHROOT/lib64/$(basename "$lib")" ;;
          /usr/lib64/*) cp -L "$lib" "$BASHROOT/lib64/$(basename "$lib")" ;;
          *) cp -L "$lib" "$BASHROOT/usr/lib/$(basename "$lib")" ;;
        esac
    done
}

copy_bin_and_libs /usr/bin/bash
copy_bin_and_libs /usr/bin/ls
copy_bin_and_libs /usr/bin/cat
copy_bin_and_libs /usr/bin/uname
cp -L "$BASHROOT/usr/bin/bash" "$BASHROOT/bin/sh"
printf 'hello from craft bash microvm!\n' > "$BASHROOT/hello.txt"

echo "  MKFS   build/bash-rootfs.ext2 (24 MiB, 4 KiB blocks)"
rm -f "$BUILD/bash-rootfs.ext2"
dd if=/dev/zero of="$BUILD/bash-rootfs.ext2" bs=1M count=24 status=none
mke2fs -q -t ext2 -b 4096 -d "$BASHROOT" "$BUILD/bash-rootfs.ext2"

echo "  BOOT   /usr/bin/bash on Craft kernel (QEMU microvm)"
rm -f "$BUILD/bash-boot.log"
timeout 20 qemu-system-x86_64 \
    -M microvm,isa-serial=on,rtc=off \
    -m 256M \
    -no-reboot \
    -display none \
    -serial file:"$BUILD/bash-boot.log" \
    -monitor none \
    -kernel "$BUILD/vmlinux" \
    -drive id=root,file="$BUILD/bash-rootfs.ext2",format=raw,if=none \
    -device virtio-blk-device,drive=root \
    -append "console=ttyS0 root=/dev/vda init=/usr/bin/bash init_cmd=echo BASH_ALIVE && uname -a && cat /hello.txt && echo BASH_TEST_PASSED" \
    >/dev/null 2>&1 || true

cat "$BUILD/bash-boot.log"
grep -q "BASH_TEST_PASSED" "$BUILD/bash-boot.log"
echo "=== DYNAMIC /usr/bin/bash PASSED ON CRAFT KERNEL ==="
