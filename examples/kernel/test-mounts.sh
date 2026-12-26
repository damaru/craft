#!/bin/sh
# End-to-end Milestone 2 test:
# - Boots real dynamic /usr/bin/bash DIRECTLY from a live host directory (--root=...,ro) — NO disk image!
# - Attaches two Docker-style host bind mounts:
#     --mount type=bind,src=<tmp>/rw_data,dst=/data,rw
#     --mount type=bind,src=<tmp>/ro_data,dst=/ro_data,readonly
# - Verifies:
#     1. Reading /hello.txt from ro host root works
#     2. Writing to /ro_fail.txt on ro root fails (EROFS)
#     3. Reading /ro_data/secret.txt succeeds and writing /ro_data/x fails (EROFS)
#     4. Writing /data/from_guest.txt succeeds and is IMMEDIATELY visible on host!
set -eu
cd "$(dirname "$0")"
ROOT=$(pwd)
BUILD="$ROOT/build"

# Ensure bashroot directory exists
if [ ! -d "$BUILD/bashroot/usr/bin" ]; then
    sh "$ROOT/test-bash.sh" >/dev/null
fi
sh "$ROOT/build.sh"

TMP_MNT="$BUILD/test_mounts"
rm -rf "$TMP_MNT"
mkdir -p "$TMP_MNT/rw_data" "$TMP_MNT/ro_data"
printf 'top-secret-readonly\n' > "$TMP_MNT/ro_data/secret.txt"
printf 'host-rw-initial\n' > "$TMP_MNT/rw_data/initial.txt"

LOG="$BUILD/mounts-boot.log"
rm -f "$LOG"

GUEST_CMD='echo ROOT_OK && cat /hello.txt && (echo x > /ro_fail.txt 2>/dev/null && echo BAD_ROOT_WRITE || echo PASS_ROOT_RO) && cat /ro_data/secret.txt && (echo x > /ro_data/nope.txt 2>/dev/null && echo BAD_RO_MNT || echo PASS_MNT_RO) && cat /data/initial.txt && echo written-live-to-host > /data/from_guest.txt && cat /data/from_guest.txt && cd /data && pwd && echo ALL_MOUNT_TESTS_PASSED'

sh "$ROOT/craft-vm.sh" \
    --root="$BUILD/bashroot,ro" \
    --mount "type=bind,src=$TMP_MNT/rw_data,dst=/data,rw" \
    --mount "type=bind,src=$TMP_MNT/ro_data,dst=/ro_data,readonly" \
    --init=/usr/bin/bash \
    --cmd="$GUEST_CMD" \
    --log="$LOG"

cat "$LOG"

grep -q "PASS_ROOT_RO" "$LOG"
grep -q "PASS_MNT_RO" "$LOG"
grep -q "top-secret-readonly" "$LOG"
grep -q "host-rw-initial" "$LOG"
grep -q "ALL_MOUNT_TESTS_PASSED" "$LOG"

HOST_FILE="$TMP_MNT/rw_data/from_guest.txt"
if [ ! -f "$HOST_FILE" ]; then
    echo "FAIL: guest file $HOST_FILE did not appear on host!" >&2
    exit 1
fi
CONTENT=$(cat "$HOST_FILE")
if [ "$CONTENT" != "written-live-to-host" ]; then
    echo "FAIL: unexpected host file content: '$CONTENT'" >&2
    exit 1
fi
if [ -f "$BUILD/bashroot/ro_fail.txt" ] || [ -f "$TMP_MNT/ro_data/nope.txt" ]; then
    echo "FAIL: read-only mount was modified!" >&2
    exit 1
fi

echo "PASS: live host file verified at $HOST_FILE: '$CONTENT'"
echo "=== ALL MILESTONE 2 MOUNT TESTS PASSED ==="
