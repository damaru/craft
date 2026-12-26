#!/bin/sh
# End-to-end Milestone 5 test: Wayland IPC (named AF_UNIX + SCM_RIGHTS + MAP_SHARED memfd),
# real epoll, /proc virtual files, rename, flock, fsync, copy_file_range.
set -eu
DIR="$(cd "$(dirname "$0")" && pwd)"
ROOT="$DIR/build/bashroot"
TMP_MNT="$DIR/build/m5_tmp"

sh "$DIR/build.sh"

if [ ! -x "$ROOT/usr/bin/bash" ]; then
    sh "$DIR/test-bash.sh" >/dev/null
fi

rm -rf "$TMP_MNT"
mkdir -p "$TMP_MNT"

echo "  CC     user/syscall_test.c -> bashroot/usr/bin/syscall_test"
gcc -O2 -fno-stack-protector "$DIR/user/syscall_test.c" -o "$ROOT/usr/bin/syscall_test"

OUT="$DIR/build/m5.log"
sh "$DIR/craft-vm.sh" \
    --root="$ROOT,ro" \
    --mount "type=bind,src=$TMP_MNT,dst=/tmp,rw" \
    --init=/usr/bin/syscall_test > "$OUT" 2>&1 || true

cat "$OUT"
grep -q "ALL_M5_SYSCALL_TESTS_PASSED" "$OUT"
echo "=== ALL MILESTONE 5 SYSCALL TESTS PASSED ==="
