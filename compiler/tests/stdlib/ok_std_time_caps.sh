#!/bin/sh
# Capability gating for std/time: Instant needs HAS_CLOCK_MONO; the clocked
# SystemTime operations need HAS_CLOCK_WALL; local_offset_min needs
# HAS_LOCAL_TZ; cpu_time needs HAS_C_TIME. Pure Duration/SystemTime/DateTime
# code stays available on a freestanding target.
set -u
. "$(dirname "$0")/lib.sh"

CRAFT=$(sc_craft)
sc_need_craft
HERE=$(cd "$(dirname "$0")" && pwd)
FIX="$HERE/fixtures"
D=$(sc_scratch stdlib-time-caps)
sc_trap_rm "$D"

fail() { printf 'FAIL ok_std_time_caps: %s\n' "$*" >&2; exit 1; }

check_ok() { # NAME FLAGS... FILE
    _name=$1; shift
    _file=
    for _a in "$@"; do _file=$_a; done
    set -- "$@"
    # remove last arg into _file manually
    _n=$#
    _flags=
    _i=1
    while [ "$_i" -lt "$_n" ]; do
        eval "_v=\${$_i}"
        _flags="$_flags $_v"
        _i=$((_i + 1))
    done
    # shellcheck disable=SC2086
    _out=$("$CRAFT" check --sci-dir "$D/sci.$_name" $_flags "$_file" 2>&1)
    _rc=$?
    [ "$_rc" -eq 0 ] || fail "$_name check exited $_rc: $_out"
}

check_e200() { # NAME FLAGS... FILE
    _name=$1; shift
    _n=$#
    _file=
    eval "_file=\${$_n}"
    _flags=
    _i=1
    while [ "$_i" -lt "$_n" ]; do
        eval "_v=\${$_i}"
        _flags="$_flags $_v"
        _i=$((_i + 1))
    done
    # shellcheck disable=SC2086
    _out=$("$CRAFT" check --sci-dir "$D/sci.$_name" $_flags "$_file" 2>&1)
    _rc=$?
    [ "$_rc" -ne 0 ] || fail "$_name unexpectedly succeeded"
    printf '%s\n' "$_out" | grep -q 'E200' || fail "$_name missing E200: $_out"
}

# All names present on the default posix binding.
check_ok posix_instant --target=linux-x86_64 --os-binding=posix "$FIX/ok_std_time_caps_instant.craft"
check_ok posix_wall --target=linux-x86_64 --os-binding=posix "$FIX/ok_std_time_caps_wall.craft"
check_ok posix_local --target=linux-x86_64 --os-binding=posix "$FIX/ok_std_time_caps_local.craft"
check_ok posix_cpu --target=linux-x86_64 --os-binding=posix "$FIX/ok_std_time_caps_cpu.craft"
check_ok posix_pure --target=linux-x86_64 --os-binding=posix "$FIX/ok_std_time_caps_pure.craft"

# stdc has no monotonic clock and no local timezone; wall clock and cpu_time remain.
check_e200 stdc_instant --target=linux-x86_64 --os-binding=stdc "$FIX/ok_std_time_caps_instant.craft"
check_e200 stdc_local --target=linux-x86_64 --os-binding=stdc "$FIX/ok_std_time_caps_local.craft"
check_ok stdc_wall --target=linux-x86_64 --os-binding=stdc "$FIX/ok_std_time_caps_wall.craft"
check_ok stdc_cpu --target=linux-x86_64 --os-binding=stdc "$FIX/ok_std_time_caps_cpu.craft"
check_ok stdc_pure --target=linux-x86_64 --os-binding=stdc "$FIX/ok_std_time_caps_pure.craft"
check_ok stdc_clocked --target=linux-x86_64 --os-binding=stdc "$FIX/ok_std_time_caps_stdc.craft"

# A target without c_time has no cpu_time.
check_e200 ctime_off_cpu --target=linux-x86_64 --os-binding=posix --target-key c-time=0 "$FIX/ok_std_time_caps_cpu.craft"
check_ok ctime_off_pure --target=linux-x86_64 --os-binding=posix --target-key c-time=0 "$FIX/ok_std_time_caps_pure.craft"

# Freestanding has no OS clock capabilities; pure time arithmetic stays.
check_e200 free_instant --target=linux-x86_64 --freestanding "$FIX/ok_std_time_caps_instant.craft"
check_e200 free_wall --target=linux-x86_64 --freestanding "$FIX/ok_std_time_caps_wall.craft"
check_e200 free_local --target=linux-x86_64 --freestanding "$FIX/ok_std_time_caps_local.craft"
check_e200 free_ctime_off_cpu --target=linux-x86_64 --freestanding --target-key c-time=0 "$FIX/ok_std_time_caps_cpu.craft"
check_ok free_pure --target=linux-x86_64 --freestanding "$FIX/ok_std_time_caps_pure.craft"

printf 'PASS ok_std_time_caps\n'
