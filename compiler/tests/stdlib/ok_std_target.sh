#!/bin/sh
# Runtime smoke, constant matrix and diagnostic tests for std/target.
set -u
. "$(dirname "$0")/lib.sh"

# Runtime smoke: every intrinsic constant is usable in run-time code.
std_case ok_std_target "$(dirname "$0")/fixtures/ok_std_target.craft" \
    --exit 0 --out ""

CRAFT=$(sc_craft)
sc_need_craft
HERE=$(cd "$(dirname "$0")" && pwd)
CONSTS="$HERE/fixtures/ok_std_target_consts.craft"
D=$(sc_scratch stdlib-target-matrix)
sc_trap_rm "$D"

fail() {
    printf 'FAIL ok_std_target: %s\n' "$*" >&2
    exit 1
}

# Baseline expectation for --target=linux-x86_64 (hosted LP64, posix OS and
# thread bindings, boehm GC, system math, all C capabilities).
base_host() {
    cat <<'EOF'
ARCH = 1
OS = 1
ENDIAN = 0
PTR_BITS = 64
USIZE_BITS = 64
HAS_GC = true
HAS_THREADS = true
HAS_CLOCK = true
HAS_LOCK_FREE_ATOMIC64 = true
HOSTED = true
DEBUG = true
HAS_C_SETJMP = true
HAS_C_STDIO = true
HAS_C_STDLIB = true
HAS_C_TIME = true
HAS_C_MEM = true
MATH_BINDING_SYSTEM = true
MATH_BINDING_CORE_MATH = false
MATH_BINDING_NONE = false
HAS_ARGS = true
HAS_ENV_READ = true
HAS_ENV = true
HAS_CWD = true
HAS_SIGNALS = true
HAS_SIGNALS_POSIX = true
HAS_ENTROPY = true
HAS_FS_STDC = false
HAS_FS = true
HAS_SYMLINK = true
HAS_PROCESS = true
HAS_SHELL = true
HAS_CLOCK_MONO = true
HAS_CLOCK_WALL = true
HAS_LOCAL_TZ = true
HAS_NET = true
HAS_TERM = true
EOF
}

write_expected() { # write_expected FILE KEY=VALUE...
    _we_out=$1
    shift
    base_host | while IFS= read -r _we_line; do
        _we_key=${_we_line%% = *}
        for _we_kv in "$@"; do
            case $_we_kv in
            "$_we_key="*) _we_line="$_we_key = ${_we_kv#*=}" ;;
            esac
        done
        printf '%s\n' "$_we_line"
    done >"$_we_out"
}

expect_dump() { # expect_dump NAME SRC EXPECT_FILE FLAGS...
    _ed_name=$1
    _ed_src=$2
    _ed_exp=$3
    shift 3
    _ed_rc=0
    sc_cmd "$SC_TIMEOUT" "$CRAFT" check --dump-consts \
        --sci-dir "$D/sci.$_ed_name" "$@" "$_ed_src" \
        >"$D/out.$_ed_name" 2>"$D/err.$_ed_name" || _ed_rc=$?
    if [ "$_ed_rc" -ne 0 ]; then
        fail "$_ed_name: check exited $_ed_rc: $(tr '\n' ' ' <"$D/err.$_ed_name")"
    fi
    if ! cmp -s "$_ed_exp" "$D/out.$_ed_name"; then
        _ed_diff=$(diff -u "$_ed_exp" "$D/out.$_ed_name" | sed -n '3,24p' |
            tr '\n' ' ')
        fail "$_ed_name: wrong constants: $_ed_diff"
    fi
    printf 'PASS ok_std_target_consts_%s\n' "$_ed_name"
}

expect_consts() { # expect_consts NAME EXPECT_FILE FLAGS...
    _ec_name=$1
    _ec_exp=$2
    shift 2
    expect_dump "$_ec_name" "$CONSTS" "$_ec_exp" "$@"
}

expect_fail() { # expect_fail NAME WANT_RC CODE MESSAGE CMD...
    _ef_name=$1
    _ef_want=$2
    _ef_code=$3
    _ef_msg=$4
    shift 4
    _ef_rc=0
    sc_cmd "$SC_TIMEOUT" "$@" >"$D/$_ef_name.out" 2>"$D/$_ef_name.err" ||
        _ef_rc=$?
    if [ "$_ef_rc" -ne "$_ef_want" ]; then
        fail "$_ef_name: exit $_ef_rc, wanted $_ef_want: $(tr '\n' ' ' <"$D/$_ef_name.err")"
    fi
    grep -q -- "$_ef_code" "$D/$_ef_name.err" ||
        fail "$_ef_name: missing $_ef_code: $(tr '\n' ' ' <"$D/$_ef_name.err")"
    if [ -n "$_ef_msg" ]; then
        grep -qF -- "$_ef_msg" "$D/$_ef_name.err" ||
            fail "$_ef_name: missing '$_ef_msg': $(tr '\n' ' ' <"$D/$_ef_name.err")"
    fi
    printf 'PASS ok_std_target_%s\n' "$_ef_name"
}

# --- all constants across presets, overrides and binding selections -------

write_expected "$D/exp.host"
expect_consts host "$D/exp.host" --target=linux-x86_64

write_expected "$D/exp.aarch64" ARCH=3
expect_consts aarch64 "$D/exp.aarch64" --target=linux-aarch64

write_expected "$D/exp.release" DEBUG=false
expect_consts release "$D/exp.release" --target=linux-x86_64 --release

write_expected "$D/exp.ptr32" PTR_BITS=32 USIZE_BITS=32
expect_consts ptr32 "$D/exp.ptr32" --target=linux-x86_64 --ptr-bits 32

write_expected "$D/exp.free" \
    HOSTED=false \
    HAS_ARGS=false HAS_ENV_READ=false HAS_ENV=false HAS_CWD=false \
    HAS_SIGNALS=false HAS_SIGNALS_POSIX=false HAS_ENTROPY=false \
    HAS_FS_STDC=false HAS_FS=false HAS_SYMLINK=false HAS_PROCESS=false \
    HAS_SHELL=false HAS_CLOCK_MONO=false HAS_CLOCK_WALL=false \
    HAS_LOCAL_TZ=false HAS_NET=false HAS_TERM=false
expect_consts freestanding "$D/exp.free" \
    --target=linux-x86_64 --freestanding

write_expected "$D/exp.gc0" HAS_GC=false
expect_consts gc_none "$D/exp.gc0" --target=linux-x86_64 --gc-binding=none
write_expected "$D/exp.gc1"
expect_consts gc_boehm "$D/exp.gc1" --target=linux-x86_64 --gc-binding=boehm

write_expected "$D/exp.thr_single" HAS_THREADS=false
expect_consts thread_single "$D/exp.thr_single" \
    --target=linux-x86_64 --thread-binding=single
write_expected "$D/exp.thr_none" \
    HAS_THREADS=false HAS_CLOCK=false HAS_LOCK_FREE_ATOMIC64=false
expect_consts thread_none "$D/exp.thr_none" \
    --target=linux-x86_64 --thread-binding=none
write_expected "$D/exp.thr_c11"
expect_consts thread_c11 "$D/exp.thr_c11" \
    --target=linux-x86_64 --thread-binding=c11

write_expected "$D/exp.os_posix"
expect_consts os_posix "$D/exp.os_posix" \
    --target=linux-x86_64 --os-binding=posix
write_expected "$D/exp.os_stdc" \
    HAS_ENV=false HAS_CWD=false HAS_SIGNALS_POSIX=false HAS_ENTROPY=false \
    HAS_FS_STDC=true HAS_FS=false HAS_SYMLINK=false HAS_PROCESS=false \
    HAS_CLOCK_MONO=false HAS_LOCAL_TZ=false HAS_NET=false HAS_TERM=false
expect_consts os_stdc "$D/exp.os_stdc" \
    --target=linux-x86_64 --os-binding=stdc
write_expected "$D/exp.os_none" \
    HAS_ARGS=false HAS_ENV_READ=false HAS_ENV=false HAS_CWD=false \
    HAS_SIGNALS=false HAS_SIGNALS_POSIX=false HAS_ENTROPY=false \
    HAS_FS_STDC=false HAS_FS=false HAS_SYMLINK=false HAS_PROCESS=false \
    HAS_SHELL=false HAS_CLOCK_MONO=false HAS_CLOCK_WALL=false \
    HAS_LOCAL_TZ=false HAS_NET=false HAS_TERM=false
expect_consts os_none "$D/exp.os_none" \
    --target=linux-x86_64 --os-binding=none

write_expected "$D/exp.math_system"
expect_consts math_system "$D/exp.math_system" \
    --target=linux-x86_64 --math-binding=system
write_expected "$D/exp.math_core" \
    MATH_BINDING_SYSTEM=false MATH_BINDING_CORE_MATH=true
expect_consts math_core "$D/exp.math_core" \
    --target=linux-x86_64 --math-binding=core-math
write_expected "$D/exp.math_none" \
    MATH_BINDING_SYSTEM=false MATH_BINDING_NONE=true
expect_consts math_none "$D/exp.math_none" \
    --target=linux-x86_64 --math-binding=none

write_expected "$D/exp.c_off" \
    HAS_C_SETJMP=false HAS_C_STDIO=false HAS_C_STDLIB=false \
    HAS_C_TIME=false HAS_C_MEM=false
expect_consts c_caps_off "$D/exp.c_off" \
    --target=linux-x86_64 \
    --target-key c-setjmp=false --target-key c-stdio=false \
    --target-key c-stdlib=false --target-key c-time=false \
    --target-key c-mem=false

write_expected "$D/exp.arm32" \
    ARCH=2 OS=0 PTR_BITS=32 USIZE_BITS=32 \
    HAS_GC=false HAS_THREADS=false HOSTED=false DEBUG=false \
    HAS_C_SETJMP=false HAS_C_STDIO=false HAS_C_STDLIB=false \
    HAS_C_TIME=false HAS_C_MEM=false \
    MATH_BINDING_SYSTEM=false MATH_BINDING_CORE_MATH=true \
    HAS_ARGS=false HAS_ENV_READ=false HAS_ENV=false HAS_CWD=false \
    HAS_SIGNALS=false HAS_SIGNALS_POSIX=false HAS_ENTROPY=false \
    HAS_FS_STDC=false HAS_FS=false HAS_SYMLINK=false HAS_PROCESS=false \
    HAS_SHELL=false HAS_CLOCK_MONO=false HAS_CLOCK_WALL=false \
    HAS_LOCAL_TZ=false HAS_NET=false HAS_TERM=false
expect_consts arm32 "$D/exp.arm32" --target=arm32-none --release

# A user target file: unknown arch/OS become Other, big-endian is exposed,
# and all bindings/capabilities come from its keys.
cat >"$D/board.target" <<'EOF'
arch = riscv128
os = plan9
endian = big
ptr_bits = 32
usize_bits = 32
hosted = 0
gc_binding = none
thread_binding = single
os_binding = none
math = core-math
c_setjmp = 0
c_stdio = 0
c_stdlib = 0
c_time = 0
c_mem = 0
size_ptr = 4
align_ptr = 4
size_fnptr = 4
align_fnptr = 4
size_usize = 4
align_usize = 4
size_isize = 4
align_isize = 4
size_c_long = 4
align_c_long = 4
EOF
write_expected "$D/exp.board" \
    ARCH=7 OS=7 ENDIAN=1 PTR_BITS=32 USIZE_BITS=32 \
    HAS_GC=false HAS_THREADS=false HOSTED=false DEBUG=false \
    HAS_C_SETJMP=false HAS_C_STDIO=false HAS_C_STDLIB=false \
    HAS_C_TIME=false HAS_C_MEM=false \
    MATH_BINDING_SYSTEM=false MATH_BINDING_CORE_MATH=true \
    HAS_ARGS=false HAS_ENV_READ=false HAS_ENV=false HAS_CWD=false \
    HAS_SIGNALS=false HAS_SIGNALS_POSIX=false HAS_ENTROPY=false \
    HAS_FS_STDC=false HAS_FS=false HAS_SYMLINK=false HAS_PROCESS=false \
    HAS_SHELL=false HAS_CLOCK_MONO=false HAS_CLOCK_WALL=false \
    HAS_LOCAL_TZ=false HAS_NET=false HAS_TERM=false
expect_consts board_other "$D/exp.board" \
    --target "$D/board.target" --release

# --- cross-unit configuration-consistent constant folding -----------------

cat >"$D/cross_dep.craft" <<'EOF'
use t = include(std/target.craft);
pub const DEP_BITS: u32 = t.PTR_BITS;
pub const DEP_WORDS: u32 = t.USIZE_BITS / 32;
EOF
cat >"$D/cross_main.craft" <<'EOF'
use t = include(std/target.craft);
use d = include("cross_dep.craft");
const MAIN_BITS: u32 = t.PTR_BITS;
const FROM_DEP: u32 = d.DEP_BITS;
const WORDS: u32 = d.DEP_WORDS;
when (t.PTR_BITS == d.DEP_BITS) {
    const SAME: i32 = 1;
} else {
    const SAME: i32 = 2;
}
fn main() -> i32 { return SAME; }
EOF
cat >"$D/exp.cross32" <<'EOF'
MAIN_BITS = 32
FROM_DEP = 32
WORDS = 1
SAME = 1
EOF
expect_dump cross32 "$D/cross_main.craft" "$D/exp.cross32" \
    --target=linux-x86_64 --ptr-bits 32
cat >"$D/exp.cross64" <<'EOF'
MAIN_BITS = 64
FROM_DEP = 64
WORDS = 2
SAME = 1
EOF
expect_dump cross64 "$D/cross_main.craft" "$D/exp.cross64" \
    --target=linux-x86_64

# --- target diagnostics ----------------------------------------------------

# E300: enum kinds do not unify with each other.
cat >"$D/e300_os.craft" <<'EOF'
use t = include(std/target.craft);
fn same() -> bool { return t.ARCH == t.OS; }
fn main() -> i32 { return 0; }
EOF
expect_fail e300_arch_os 1 E300 "Arch" \
    "$CRAFT" check --sci-dir "$D/sci.e300_os" "$D/e300_os.craft"

cat >"$D/e300_endian.craft" <<'EOF'
use t = include(std/target.craft);
fn same() -> bool { return t.ARCH == t.ENDIAN; }
fn main() -> i32 { return 0; }
EOF
expect_fail e300_arch_endian 1 E300 "Endian" \
    "$CRAFT" check --sci-dir "$D/sci.e300_endian" "$D/e300_endian.craft"

# E200: unknown constant and unknown enum variant.
cat >"$D/e200_const.craft" <<'EOF'
use t = include(std/target.craft);
const X: u32 = t.NO_SUCH;
fn main() -> i32 { return 0; }
EOF
expect_fail e200_unknown_constant 1 E200 "NO_SUCH" \
    "$CRAFT" check --sci-dir "$D/sci.e200_const" "$D/e200_const.craft"

cat >"$D/e200_variant.craft" <<'EOF'
use t = include(std/target.craft);
fn main() -> i32 {
    if t.ARCH == t.Arch.Riscv128 { return 1; }
    return 0;
}
EOF
expect_fail e200_unknown_variant 1 E200 "Riscv128" \
    "$CRAFT" check --sci-dir "$D/sci.e200_variant" "$D/e200_variant.craft"

# E203: an unqualified import of target clashes with another module's OS.
cat >"$D/other.craft" <<'EOF'
pub const OS: i32 = 7;
EOF
cat >"$D/e203.craft" <<'EOF'
include(std/target.craft);
include("other.craft");
fn main() -> i32 { return OS as i32; }
EOF
expect_fail e203_unqualified_os 1 E203 "OS" \
    "$CRAFT" check --sci-dir "$D/sci.e203" "$D/e203.craft"

# E602: a when condition must be a compile-time bool.
cat >"$D/e602.craft" <<'EOF'
use t = include(std/target.craft);
when (t.PTR_BITS) {
    const A: i32 = 1;
}
fn main() -> i32 { return 0; }
EOF
expect_fail e602_when_not_bool 1 E602 "when condition must be bool" \
    "$CRAFT" check --sci-dir "$D/sci.e602" "$D/e602.craft"

# E214: GC features need a selected GC binding.
cat >"$D/e214_gc.craft" <<'EOF'
fn main() -> i32 {
    var x: gc(i32) = gc.new(3);
    return *x;
}
EOF
expect_fail e214_gc_none 1 E214 "gc-binding=none" \
    "$CRAFT" check --sci-dir "$D/sci.e214_gc" --gc-binding=none \
    "$D/e214_gc.craft"

# E214: setjmp needs the target C capability c_setjmp.
cat >"$D/e214_setjmp.craft" <<'EOF'
use sj = include(std/setjmp.craft);
fn main() -> i32 {
    var b: sj.JmpBuf;
    unsafe {
        match sj.setjmp(^b) {
            0 => { return 1; }
            _ => { return 0; }
        }
    }
}
EOF
expect_fail e214_setjmp_cap 1 E214 "c_setjmp" \
    "$CRAFT" check --sci-dir "$D/sci.e214_setjmp" \
    --target-key c-setjmp=0 --check-target "$D/e214_setjmp.craft"

# E404: a dependency compiled under another target configuration is stale;
# --no-rebuild refuses it, while a normal check rebuilds it.
mkdir -p "$D/stale"
cat >"$D/stale/dep.craft" <<'EOF'
use t = include(std/target.craft);
pub const B: u32 = t.PTR_BITS;
EOF
cat >"$D/stale/main.craft" <<'EOF'
include("dep.craft");
fn main() -> i32 { return B as i32; }
EOF
if ! sc_cmd "$SC_TIMEOUT" "$CRAFT" compile \
    --sci-dir "$D/stale/sci" --out-dir "$D/stale/out" \
    --target=linux-x86_64 --ptr-bits 32 "$D/stale/main.craft" \
    >"$D/stale/c.out" 2>"$D/stale/c.err"; then
    fail "e404 setup compile: $(tr '\n' ' ' <"$D/stale/c.err")"
fi
expect_fail e404_stale_target 1 E404 "configuration changed" \
    "$CRAFT" check --no-rebuild --sci-dir "$D/stale/sci" \
    --target=linux-x86_64 "$D/stale/main.craft"
if ! sc_cmd "$SC_TIMEOUT" "$CRAFT" check --sci-dir "$D/stale/sci" \
    --target=linux-x86_64 "$D/stale/main.craft" \
    >"$D/stale/r.out" 2>"$D/stale/r.err"; then
    fail "e404 rebuild after target change: $(tr '\n' ' ' <"$D/stale/r.err")"
fi
printf 'PASS ok_std_target_e404_rebuild\n'

# E405: the C pointer-width check rejects a configuration that disagrees
# with the C compiler.
cat >"$D/e405.craft" <<'EOF'
use t = include(std/target.craft);
const B: u32 = t.PTR_BITS;
fn main() -> i32 { return B as i32; }
EOF
expect_fail e405_width_check 2 E405 "pointer width" \
    "$CRAFT" compile --sci-dir "$D/sci.e405" --out-dir "$D/out.e405" \
    --strict-c --target=linux-x86_64 --ptr-bits 32 "$D/e405.craft"
