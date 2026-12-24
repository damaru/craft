#!/bin/sh
# Capability gating for std/os: a selected binding lacking HAS_ENV/HAS_CWD/
# HAS_ENTROPY/HAS_SIGNALS_POSIX makes those items absent (E200), while the
# capabilities stdc has (args, env_get, signals with Interrupt/Terminate)
# remain usable; freestanding keeps the declarations for E214 at the use.
set -u
. "$(dirname "$0")/lib.sh"

CRAFT=$(sc_craft)
sc_need_craft
HERE=$(cd "$(dirname "$0")" && pwd)
FIX="$HERE/fixtures"
D=$(sc_scratch stdlib-os-caps)
sc_trap_rm "$D"

fail() { printf 'FAIL ok_std_os_caps: %s\n' "$*" >&2; exit 1; }

# POSIX binding (all capabilities on) accepts every capability fixture.
for f in env env_get cwd entropy signal basic; do
    _out=$("$CRAFT" check --sci-dir "$D/sci.posix.$f" --target=linux-x86_64 \
        --os-binding=posix "$FIX/ok_std_os_caps_$f.craft" 2>&1)
    [ $? -eq 0 ] || fail "posix $f check failed: $_out"
done

# stdc keeps args/env_get/signals(Interrupt/Terminate) and lacks the rest.
for f in env cwd entropy signal; do
    _out=$("$CRAFT" check --sci-dir "$D/sci.stdc.$f" --target=linux-x86_64 \
        --os-binding=stdc "$FIX/ok_std_os_caps_$f.craft" 2>&1)
    _rc=$?
    [ "$_rc" -ne 0 ] || fail "stdc $f unexpectedly succeeded"
    printf '%s\n' "$_out" | grep -q 'E200' || fail "stdc $f missing E200: $_out"
done
_out=$("$CRAFT" check --sci-dir "$D/sci.stdc.env_get" --target=linux-x86_64 \
    --os-binding=stdc "$FIX/ok_std_os_caps_env_get.craft" 2>&1)
[ $? -eq 0 ] || fail "stdc env_get check failed: $_out"
_out=$("$CRAFT" check --sci-dir "$D/sci.stdc.basic" --target=linux-x86_64 \
    --os-binding=stdc "$FIX/ok_std_os_caps_basic.craft" 2>&1)
[ $? -eq 0 ] || fail "stdc basic check failed: $_out"

# Freestanding keeps declarations so capability use stays E214 at the call.
_out=$("$CRAFT" check --sci-dir "$D/sci.free.all" --target=linux-x86_64 \
    --freestanding "$FIX/ok_std_os_caps_all.craft" 2>&1)
[ $? -eq 0 ] || fail "freestanding declarations missing: $_out"

printf 'PASS ok_std_os_caps\n'
