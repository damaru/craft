#!/bin/sh
# End-to-end Milestone 3 test: real dynamically-linked glibc pthreads + futex + eventfd2 + memfd_create!
set -eu
cd "$(dirname "$0")"
ROOT=$(pwd)
BUILD="$ROOT/build"
CC="${CC:-cc}"

if [ ! -d "$BUILD/bashroot/usr/bin" ]; then
    sh "$ROOT/test-bash.sh" >/dev/null
fi
sh "$ROOT/build.sh"

echo "  CC     user/pthread_test.c -> bashroot/usr/bin/pthread_test"
$CC -O2 -Wall -Wextra -pthread "$ROOT/user/pthread_test.c" -o "$BUILD/bashroot/usr/bin/pthread_test"

LOG="$BUILD/threads-boot.log"
rm -f "$LOG"

sh "$ROOT/craft-vm.sh" \
    --root="$BUILD/bashroot,ro" \
    --init=/usr/bin/pthread_test \
    --log="$LOG"

cat "$LOG"
grep -q "ALL_THREAD_TESTS_PASSED" "$LOG"
echo "=== ALL MILESTONE 3 THREAD TESTS PASSED ==="
