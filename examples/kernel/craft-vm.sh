#!/bin/sh
# Craft MicroVM Sandbox Launcher
#
# Usage:
#   craft-vm.sh --root=/path/to/dir[,ro|rw] [--mount type=bind,src=...,dst=...[,readonly|ro|rw]]...
#               [--init=/usr/bin/bash] [--cmd="..."] [--mem=256] [--backend=qemu|firecracker]
#
# Examples:
#   ./craft-vm.sh --root=build/bashroot,ro --mount type=bind,src=/tmp/data,dst=/data,rw --init=/usr/bin/bash
#   ./craft-vm.sh --root=build/bash-rootfs.ext2,rw --backend=firecracker --init=/usr/bin/bash
set -eu
SCRIPT_DIR=$(cd "$(dirname "$0")" && pwd)
BUILD="$SCRIPT_DIR/build"

ROOT_SPEC=""
ROOT_PATH=""
ROOT_RO=0
INIT_BIN="/init"
INIT_CMD=""
MEM_MB=256
BACKEND="qemu"
SERIAL_LOG=""
ENABLE_NET=0

# Collected bind mounts (up to 7)
M_COUNT=0
QEMU_DEV_ARGS=""
CMDLINE_MOUNTS=""

usage() {
    cat >&2 <<EOF
Usage: $0 --root=PATH[,ro|rw] [--mount type=bind,src=HOST,dst=GUEST[,readonly|ro|rw]]...
          [--init=BIN] [--cmd=CMD] [--mem=MB] [--backend=qemu|firecracker] [--log=FILE]
EOF
    exit 2
}

parse_mount() {
    spec="$1"
    m_src=""
    m_dst=""
    m_ro=0
    OLD_IFS="$IFS"
    IFS=','
    for kv in $spec; do
        case "$kv" in
          type=*) ;;
          src=*|source=*) m_src="${kv#*=}" ;;
          dst=*|target=*) m_dst="${kv#*=}" ;;
          readonly|ro|readonly=true|ro=1) m_ro=1 ;;
          rw|readonly=false) m_ro=0 ;;
          *) echo "craft-vm: unknown mount option '$kv'" >&2; exit 2 ;;
        esac
    done
    IFS="$OLD_IFS"
    if [ -z "$m_src" ] || [ -z "$m_dst" ]; then
        echo "craft-vm: --mount requires src=... and dst=..." >&2
        exit 2
    fi
    if [ ! -d "$m_src" ]; then
        echo "craft-vm: bind mount src '$m_src' is not a directory" >&2
        exit 2
    fi
    m_src_abs=$(cd "$m_src" && pwd)
    tag="m${M_COUNT}"
    M_COUNT=$((M_COUNT + 1))
    ro_str="rw"
    q_ro=""
    if [ "$m_ro" = 1 ]; then
        ro_str="ro"
        q_ro=",readonly=on"
    fi
    QEMU_DEV_ARGS="$QEMU_DEV_ARGS -fsdev local,id=fs_${tag},path=${m_src_abs},security_model=none${q_ro} -device virtio-9p-device,fsdev=fs_${tag},mount_tag=${tag}"
    CMDLINE_MOUNTS="$CMDLINE_MOUNTS mount=9p:${tag}:${m_dst}:${ro_str}"
}

while [ $# -gt 0 ]; do
    case "$1" in
      --root=*) ROOT_SPEC="${1#--root=}" ;;
      --root) shift; ROOT_SPEC="${1:-}" ;;
      --mount=*) parse_mount "${1#--mount=}" ;;
      --mount) shift; parse_mount "${1:-}" ;;
      --init=*) INIT_BIN="${1#--init=}" ;;
      --init) shift; INIT_BIN="${1:-}" ;;
      --cmd=*) INIT_CMD="${1#--cmd=}" ;;
      --cmd) shift; INIT_CMD="${1:-}" ;;
      --mem=*) MEM_MB="${1#--mem=}" ;;
      --backend=*) BACKEND="${1#--backend=}" ;;
      --net) ENABLE_NET=1 ;;
      --log=*) SERIAL_LOG="${1#--log=}" ;;
      -h|--help) usage ;;
      *) echo "craft-vm: unknown argument '$1'" >&2; usage ;;
    esac
    shift
done

[ -n "$ROOT_SPEC" ] || usage

# Parse --root=PATH[,ro|rw]
case "$ROOT_SPEC" in
  *,ro|*,readonly)
      ROOT_PATH="${ROOT_SPEC%,*}"
      ROOT_RO=1
      ;;
  *,rw)
      ROOT_PATH="${ROOT_SPEC%,*}"
      ROOT_RO=0
      ;;
  *)
      ROOT_PATH="$ROOT_SPEC"
      ROOT_RO=0
      ;;
esac

[ -f "$BUILD/vmlinux" ] || sh "$SCRIPT_DIR/build.sh"

NOW_EPOCH=$(date +%s)
CMDLINE="console=ttyS0 reboot=k panic=1 pci=off init=${INIT_BIN} epoch=${NOW_EPOCH}"
[ "$ROOT_RO" = 1 ] && CMDLINE="$CMDLINE root_ro=1"
[ -n "$CMDLINE_MOUNTS" ] && CMDLINE="$CMDLINE${CMDLINE_MOUNTS}"
[ -n "$INIT_CMD" ] && CMDLINE="$CMDLINE init_cmd=${INIT_CMD}"

if [ "$BACKEND" = "firecracker" ]; then
    FC="${FIRECRACKER:-firecracker}"
    if ! command -v "$FC" >/dev/null 2>&1; then
        echo "craft-vm: firecracker not found in PATH" >&2
        exit 2
    fi
    if [ -d "$ROOT_PATH" ]; then
        echo "craft-vm: note: upstream Firecracker uses virtio-blk; packing '$ROOT_PATH' into temp ext2 image..." >&2
        TMP_IMG="$BUILD/fc-root.ext2"
        rm -f "$TMP_IMG"
        dd if=/dev/zero of="$TMP_IMG" bs=1M count=32 status=none
        mke2fs -q -t ext2 -b 4096 -d "$ROOT_PATH" "$TMP_IMG"
        ROOT_IMG="$TMP_IMG"
    else
        ROOT_IMG=$(cd "$(dirname "$ROOT_PATH")" && pwd)/$(basename "$ROOT_PATH")
    fi
    RO_JSON="false"
    [ "$ROOT_RO" = 1 ] && RO_JSON="true"
    CFG="$BUILD/craft-vm-fc.json"
    cat > "$CFG" <<EOF
{
  "boot-source": {
    "kernel_image_path": "$BUILD/vmlinux",
    "boot_args": "$CMDLINE"
  },
  "drives": [
    {
      "drive_id": "rootfs",
      "path_on_host": "$ROOT_IMG",
      "is_root_device": true,
      "is_read_only": $RO_JSON
    }
  ],
  "machine-config": {
    "vcpu_count": 1,
    "mem_size_mib": $MEM_MB
  }
}
EOF
    if [ -t 0 ] && [ -z "$INIT_CMD" ]; then
        OLD_STTY=$(stty -g)
        trap 'stty "$OLD_STTY"' EXIT INT TERM
        stty -icanon -echo
    fi
    "$FC" --no-api --config-file "$CFG"
    exit $?
fi

# QEMU microvm backend (supports BOTH live host folder via virtio-9p AND ext2 image via virtio-blk!)
ROOT_DEV_ARGS=""
if [ -d "$ROOT_PATH" ]; then
    ROOT_ABS=$(cd "$ROOT_PATH" && pwd)
    Q_RO=""
    [ "$ROOT_RO" = 1 ] && Q_RO=",readonly=on"
    ROOT_DEV_ARGS="-fsdev local,id=fs_root,path=${ROOT_ABS},security_model=none${Q_RO} -device virtio-9p-device,fsdev=fs_root,mount_tag=root"
elif [ -f "$ROOT_PATH" ]; then
    ROOT_ABS=$(cd "$(dirname "$ROOT_PATH")" && pwd)/$(basename "$ROOT_PATH")
    Q_RO=""
    [ "$ROOT_RO" = 1 ] && Q_RO=",readonly=on"
    ROOT_DEV_ARGS="-drive id=root,file=${ROOT_ABS},format=raw,if=none${Q_RO} -device virtio-blk-device,drive=root"
else
    echo "craft-vm: root path '$ROOT_PATH' does not exist" >&2
    exit 2
fi

KVM_FLAG=""
if [ "${USE_KVM:-1}" = "1" ] && [ -r /dev/kvm ] && [ -w /dev/kvm ]; then
    if [ -z "$SERIAL_LOG" ]; then
        KVM_FLAG="-enable-kvm"
    fi
fi

if [ "$ENABLE_NET" = 1 ]; then
    QEMU_DEV_ARGS="$QEMU_DEV_ARGS -netdev user,id=net0 -device virtio-net-device,netdev=net0"
fi

if [ -n "$SERIAL_LOG" ]; then
    # Non-interactive logged run (for automated tests)
    # shellcheck disable=SC2086
    timeout 20 qemu-system-x86_64 \
        -M microvm,isa-serial=on,rtc=off \
        $KVM_FLAG \
        -m "${MEM_MB}M" \
        -no-reboot \
        -display none \
        -serial file:"$SERIAL_LOG" \
        -monitor none \
        -kernel "$BUILD/vmlinux" \
        $ROOT_DEV_ARGS \
        $QEMU_DEV_ARGS \
        -append "$CMDLINE" \
        >/dev/null 2>&1 || true
else
    # Interactive run
    # shellcheck disable=SC2086
    exec qemu-system-x86_64 \
        -M microvm,isa-serial=on,rtc=off \
        $KVM_FLAG \
        -m "${MEM_MB}M" \
        -no-reboot \
        -nographic \
        -serial mon:stdio \
        -kernel "$BUILD/vmlinux" \
        $ROOT_DEV_ARGS \
        $QEMU_DEV_ARGS \
        -append "$CMDLINE"
fi
