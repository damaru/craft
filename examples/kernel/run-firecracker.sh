#!/bin/sh
# Launch the Craft Linux-compatible kernel inside a Firecracker microVM.
# Requires `firecracker` in PATH (or FIRECRACKER=/path/to/firecracker) and /dev/kvm.
set -eu
cd "$(dirname "$0")"
ROOT=$(pwd)
BUILD="$ROOT/build"
FC="${FIRECRACKER:-firecracker}"

if ! command -v "$FC" >/dev/null 2>&1; then
    echo "run-firecracker.sh: '$FC' not found in PATH." >&2
    echo "Install Firecracker from https://github.com/firecracker-microvm/firecracker/releases" >&2
    exit 2
fi

[ -f "$BUILD/vmlinux" ] || sh "$ROOT/build.sh"
if [ ! -f "$BUILD/rootfs.ext2" ]; then
    echo "run-firecracker.sh: missing build/rootfs.ext2 (run: sh test.sh first to generate a rootfs)" >&2
    exit 2
fi

CFG="$BUILD/firecracker.json"
cat > "$CFG" <<EOF
{
  "boot-source": {
    "kernel_image_path": "$BUILD/vmlinux",
    "boot_args": "console=ttyS0 reboot=k panic=1 pci=off"
  },
  "drives": [
    {
      "drive_id": "rootfs",
      "path_on_host": "$BUILD/rootfs.ext2",
      "is_root_device": true,
      "is_read_only": false
    }
  ],
  "machine-config": {
    "vcpu_count": 1,
    "mem_size_mib": ${MEM_MB:-128}
  }
}
EOF

echo "Launching Firecracker with $CFG ..."
exec "$FC" --no-api --config-file "$CFG"
