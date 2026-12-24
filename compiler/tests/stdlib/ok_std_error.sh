#!/bin/sh
# p14/p11: errno set/get round trips and Errno.message for 0, EDOM, ERANGE,
# EILSEQ (the platform errno.h values) and an unknown code, plus Error
# dispatch for Error(Errno), Error(Cancelled) and a user error, the target-OS
# EILSEQ table, and the check-only Error(own(T)) contract.
set -u
. "$(dirname "$0")/lib.sh"

HERE=$(cd "$(dirname "$0")" && pwd)
std_case ok_std_error "$HERE/fixtures/ok_std_error.craft" --exit 0 --out "" || exit 1

CRAFT=$(sc_craft)
sc_need_craft
BASE_TARGET="$HERE/../../targets/linux-x86_64.target"
D=$(sc_scratch stdlib-error-platform)
sc_trap_rm "$D"

fail() {
    printf 'FAIL ok_std_error: %s\n' "$*" >&2
    exit 1
}

# Cross-target builds exercise each OS branch of std/error's EILSEQ table
# without cross-compiling C; the emitted C runs on this host.
for os in macos freebsd netbsd openbsd windows; do
    sed "s/^os = linux/os = $os/" "$BASE_TARGET" >"$D/$os.target"
    STD_USE_OUT_DIR=1 std_case "ok_std_error_platform_$os" \
        "$HERE/fixtures/ok_std_error_platform.craft" --exit 0 --out "" \
        -- --target "$D/$os.target" || fail "platform target $os"
done

# Error(own(T)) is checked; generic lowering of a by-value own(T) parameter
# still miscompiles at codegen (SI-042), so this fixture is check-only.
rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" check --sci-dir "$D/sci.own" \
    "$HERE/fixtures/ok_std_error_own.craft" >"$D/own.out" 2>"$D/own.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    fail "own check exited $rc: $(tr '\n' ' ' <"$D/own.err")"
fi
printf 'PASS ok_std_error_own_check\n'
