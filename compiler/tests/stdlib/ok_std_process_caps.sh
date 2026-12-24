#!/bin/sh
# Capability gating for std/process: on a binding lacking HAS_PROCESS the
# process-facing names are absent (E200) while shell/has_shell remain; a
# freestanding target keeps the declarations so uses fail at the capability
# check instead.
set -u
. "$(dirname "$0")/lib.sh"

HERE=$(cd "$(dirname "$0")" && pwd)
FIX_SHELL="$HERE/fixtures/ok_std_process_shell.craft"
FIX_PROC="$HERE/fixtures/ok_std_process.craft"

std_case ok_std_process_shell "$FIX_SHELL" --exit 0 || exit 1

CRAFT=$(sc_craft)
sc_need_craft
D=$(sc_scratch stdlib-process-caps)
sc_trap_rm "$D"

out=$("$CRAFT" check --sci-dir "$D/sci.stdc" --target=linux-x86_64 \
    --os-binding=stdc "$FIX_SHELL" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
    printf 'FAIL ok_std_process_caps: shell-only check on stdc exited %s:\n%s\n' \
        "$rc" "$out" >&2
    exit 1
fi

out=$("$CRAFT" check --sci-dir "$D/sci.stdc.proc" --target=linux-x86_64 \
    --os-binding=stdc "$FIX_PROC" 2>&1)
rc=$?
if [ "$rc" -eq 0 ]; then
    printf 'FAIL ok_std_process_caps: stdc process use unexpectedly succeeded\n' >&2
    exit 1
fi
printf '%s\n' "$out" | grep -q 'E200' || {
    printf 'FAIL ok_std_process_caps: missing E200 for stdc process use:\n%s\n' "$out" >&2
    exit 1
}
printf '%s\n' "$out" | grep -q 'Command' || {
    printf 'FAIL ok_std_process_caps: E200 does not name Command:\n%s\n' "$out" >&2
    exit 1
}

out=$("$CRAFT" check --sci-dir "$D/sci.free" --target=linux-x86_64 \
    --freestanding "$FIX_PROC" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
    printf 'FAIL ok_std_process_caps: freestanding declarations missing:\n%s\n' \
        "$out" >&2
    exit 1
fi

printf 'PASS ok_std_process_caps\n'
