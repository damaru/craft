#!/bin/sh
# Launch an interactive dynamically-linked /usr/bin/bash session on the Craft kernel!
# Usage:
#   ./run-bash.sh              # QEMU microvm (+ KVM if available)
#   ./run-bash.sh firecracker  # Firecracker microVM
set -eu
cd "$(dirname "$0")"
ROOT=$(pwd)
BUILD="$ROOT/build"

if [ ! -f "$BUILD/bash-rootfs.ext2" ] || [ ! -f "$BUILD/vmlinux" ]; then
    sh "$ROOT/test-bash.sh" >/dev/null
fi

if [ "${1:-qemu}" = "firecracker" ]; then
    FC="${FIRECRACKER:-firecracker}"
    CFG="$BUILD/firecracker-bash.json"
    cat > "$CFG" <<EOF
{
  "boot-source": {
    "kernel_image_path": "$BUILD/vmlinux",
    "boot_args": "console=ttyS0 reboot=k panic=1 pci=off init=/usr/bin/bash"
  },
  "drives": [
    {
      "drive_id": "rootfs",
      "path_on_host": "$BUILD/bash-rootfs.ext2",
      "is_root_device": true,
      "is_read_only": false
    }
  ],
  "machine-config": {
    "vcpu_count": 1,
    "mem_size_mib": ${MEM_MB:-256}
  }
}
EOF
    if [ -t 0 ]; then
        OLD_STTY=$(stty -g)
        trap 'stty "$OLD_STTY"' EXIT INT TERM
        stty -icanon -echo
    fi
    "$FC" --no-api --config-file "$CFG"
    exit $?
fi

KVM_FLAG=""
if [ "${USE_KVM:-1}" = "1" ] && [ -r /dev/kvm ] && [ -w /dev/kvm ]; then
    KVM_FLAG="-enable-kvm"
fi

exec qemu-system-x86_64 \
    -M microvm,isa-serial=on,rtc=off \
    $KVM_FLAG \
    -m "${MEM_MB:-256}M" \
    -no-reboot \
    -nographic \
    -serial mon:stdio \
    -kernel "$BUILD/vmlinux" \
    -drive id=root,file="$BUILD/bash-rootfs.ext2",format=raw,if=none \
    -device virtio-blk-device,drive=root \
    -append "console=ttyS0 root=/dev/vda init=/usr/bin/bash"
