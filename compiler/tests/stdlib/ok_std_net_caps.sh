#!/bin/sh
# Capability gating for std/net: address API works without net support;
# stdc lacks HAS_NET so socket names are absent (E200); freestanding keeps
# the declarations.
set -u
. "$(dirname "$0")/lib.sh"

HERE=$(cd "$(dirname "$0")" && pwd)
FIX_ADDR="$HERE/fixtures/ok_std_net_addr_only.craft"
FIX_SOCK="$HERE/fixtures/ok_std_net_sock_use.craft"

std_case ok_std_net_addr_only "$FIX_ADDR" --exit 0 || exit 1

CRAFT=$(sc_craft)
sc_need_craft
D=$(sc_scratch stdlib-net-caps)
sc_trap_rm "$D"

out=$("$CRAFT" check --sci-dir "$D/sci.stdc.addr" --target=linux-x86_64 \
    --os-binding=stdc "$FIX_ADDR" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
    printf 'FAIL ok_std_net_caps: address-only check on stdc exited %s:\n%s\n' \
        "$rc" "$out" >&2
    exit 1
fi

out=$("$CRAFT" check --sci-dir "$D/sci.stdc.sock" --target=linux-x86_64 \
    --os-binding=stdc "$FIX_SOCK" 2>&1)
rc=$?
if [ "$rc" -eq 0 ]; then
    printf 'FAIL ok_std_net_caps: stdc socket use unexpectedly succeeded\n' >&2
    exit 1
fi
printf '%s\n' "$out" | grep -q 'E200' || {
    printf 'FAIL ok_std_net_caps: missing E200 for stdc socket use:\n%s\n' "$out" >&2
    exit 1
}
printf '%s\n' "$out" | grep -q 'TcpListener' || {
    printf 'FAIL ok_std_net_caps: E200 does not name TcpListener:\n%s\n' "$out" >&2
    exit 1
}

out=$("$CRAFT" check --sci-dir "$D/sci.free.addr" --target=linux-x86_64 \
    --freestanding "$FIX_ADDR" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
    printf 'FAIL ok_std_net_caps: freestanding address-only check exited %s:\n%s\n' \
        "$rc" "$out" >&2
    exit 1
fi

out=$("$CRAFT" check --sci-dir "$D/sci.free.sock" --target=linux-x86_64 \
    --freestanding "$FIX_SOCK" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
    printf 'FAIL ok_std_net_caps: freestanding declarations missing:\n%s\n' "$out" >&2
    exit 1
fi

printf 'PASS ok_std_net_caps\n'
