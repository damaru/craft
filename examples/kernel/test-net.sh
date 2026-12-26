#!/bin/sh
# End-to-end Milestone 4 test: virtio-net + AF_UNIX + UDP + multi-threaded TCP HTTP server/client!
set -eu
cd "$(dirname "$0")"
ROOT=$(pwd)
BUILD="$ROOT/build"
CC="${CC:-cc}"

if [ ! -d "$BUILD/bashroot/usr/bin" ]; then
    sh "$ROOT/test-bash.sh" >/dev/null
fi
sh "$ROOT/build.sh"

echo "  CC     user/net_test.c -> bashroot/usr/bin/net_test"
$CC -O2 -Wall -Wextra -pthread "$ROOT/user/net_test.c" -o "$BUILD/bashroot/usr/bin/net_test"

LOG="$BUILD/net-boot.log"
rm -f "$LOG"

sh "$ROOT/craft-vm.sh" \
    --root="$BUILD/bashroot,ro" \
    --net \
    --init=/usr/bin/net_test \
    --log="$LOG"

cat "$LOG"
grep -q "\[virtio-net\] found" "$LOG"
grep -q "ALL_NET_TESTS_PASSED" "$LOG"
echo "=== ALL MILESTONE 4 NETWORKING TESTS PASSED ==="
