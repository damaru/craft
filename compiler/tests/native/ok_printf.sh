#!/bin/sh
# Native slice: the printf demo, end to end.
#
# The C99 table (n21), cinclude (n22) and the stdout path (n23) together have
# to make a real program print real text.  This fixture pins the exact bytes
# the demo writes: a `str` through %s, i32 %d arithmetic, a u8 that wraps at
# 256, f64 with %.2f, a char printed as its scalar, recursive fib(10) and a
# while loop accumulating.  It runs under every C compiler this host has, so
# a lowering that only one `cc` accepts fails here.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

SAFEC=$(sc_safec)
TMP=$(sc_scratch native_printf)
sc_trap_rm "$TMP"
sc_need_safec

fail=0
pass() { printf 'PASS ok_printf: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_printf: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/printf_demo.sc" <<'EOF'
use io = cinclude("stdio.h");

fn fib(n: i32) -> i32 {
    if n < 2 { return n; }
    return fib(n - 1) + fib(n - 2);
}

fn main() -> i32 {
    const who: str = "safec";
    io.printf("hello, %s!\n", who);

    const a: i32 = 3;
    const b: i32 = 4;
    io.printf("i32 : %d + %d = %d\n", a, b, a + b);

    const u: u8 = 200;
    const w: u8 = 100;
    io.printf("u8  : %d + %d = %d (wraps at 256)\n", u, w, u + w);

    const f: f64 = 3.5;
    io.printf("f64 : %.2f * 2 = %.2f\n", f, f * 2.0);

    const c: char = 'A';
    io.printf("char: 'A' = %d\n", c);

    io.printf("fib : fib(10) = %d\n", fib(10));

    var i: i32 = 1;
    var total: i32 = 0;
    while i <= 5 {
        total = total + i;
        io.printf("loop: i = %d, total = %d\n", i, total);
        i = i + 1;
    }

    return 0;
}
EOF

cat >"$TMP/expect.out" <<'EOF'
hello, safec!
i32 : 3 + 4 = 7
u8  : 200 + 100 = 44 (wraps at 256)
f64 : 3.50 * 2 = 7.00
char: 'A' = 65
fib : fib(10) = 55
loop: i = 1, total = 1
loop: i = 2, total = 3
loop: i = 3, total = 6
loop: i = 4, total = 10
loop: i = 5, total = 15
EOF

# run_fixture LABEL [build flags...]
run_fixture() {
    rf_label=$1
    shift
    rf_dir=$TMP/$rf_label
    mkdir -p "$rf_dir"

    rc=0
    sc_cmd "$SC_TIMEOUT" "$SAFEC" build --build-dir "$rf_dir/build" "$@" "$TMP/printf_demo.sc" \
        -o "$rf_dir/demo" >"$rf_dir/build.out" 2>"$rf_dir/build.err" || rc=$?
    if [ "$rc" -eq 0 ]; then
        pass "$rf_label: safec build exits 0"
    else
        bad "$rf_label: safec build exited $rc: $(tr '\n' ' ' <"$rf_dir/build.err")"
        return
    fi

    if [ -x "$rf_dir/demo" ]; then
        pass "$rf_label: binary written"
    else
        bad "$rf_label: no executable at $rf_dir/demo"
        return
    fi

    rc=0
    "$rf_dir/demo" >"$rf_dir/run.out" 2>"$rf_dir/run.err" || rc=$?
    if [ "$rc" -eq 0 ]; then
        pass "$rf_label: program exits 0"
    else
        bad "$rf_label: program exit $rc (stderr: $(tr '\n' ' ' <"$rf_dir/run.err"))"
    fi

    if cmp -s "$rf_dir/run.out" "$TMP/expect.out"; then
        pass "$rf_label: stdout matches exactly"
    else
        bad "$rf_label: stdout differs: $(diff "$TMP/expect.out" "$rf_dir/run.out" | tr '\n' '|')"
    fi
}

# The default build, keeping the emitted C so a broken emitter cannot hide
# behind the C compiler: the translation unit must exist.
run_fixture default --keep-c
if [ -s "$TMP/default/build/printf_demo.c" ]; then
    pass "--keep-c leaves printf_demo.c"
else
    bad "no emitted C at $TMP/default/build/printf_demo.c"
fi

# Repeat under the C compiler the build actually invokes, and under every
# other one present, so a lowering accepted by only one compiler fails.
seen=
for c in "$(command -v cc || true)" "$(command -v gcc || true)" \
         "$(command -v clang || true)"; do
    [ -n "$c" ] || continue
    real=$(readlink -f "$c" 2>/dev/null || printf '%s' "$c")
    case " $seen " in *" $real "*) continue ;; esac
    seen="$seen $real"
    run_fixture "cc:$(basename "$c")" --cc "$c"
done

# Negative: an i32 where the format wants `ptr const c_char` is a type error.
cat >"$TMP/bad_fmt.sc" <<'EOF'
use io = cinclude("stdio.h");

fn main() -> i32 {
    const x: i32 = 42;
    io.printf(x);
    return 0;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$SAFEC" build --build-dir "$TMP/badfmt/build" "$TMP/bad_fmt.sc" \
    -o "$TMP/badfmt/demo" >"$TMP/badfmt.out" 2>"$TMP/badfmt.err" || rc=$?
if [ "$rc" -eq 1 ]; then
    pass "i32 format argument: build exits 1"
else
    bad "i32 format argument: build exited $rc, wanted 1"
fi
if grep -q 'error: E300' "$TMP/badfmt.err"; then
    pass "i32 format argument: stderr names E300"
else
    bad "i32 format argument: no E300: $(tr '\n' ' ' <"$TMP/badfmt.err")"
fi
if [ ! -e "$TMP/badfmt/demo" ]; then
    pass "i32 format argument: no binary"
else
    bad "i32 format argument: a binary was produced"
fi

# Negative: an unwhitelisted header is E600-slice, exit 1, no binary.
cat >"$TMP/bad_inc.sc" <<'EOF'
use u = cinclude("unistd.h");

fn main() -> i32 { return 0; }
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$SAFEC" build --build-dir "$TMP/badinc/build" "$TMP/bad_inc.sc" \
    -o "$TMP/badinc/demo" >"$TMP/badinc.out" 2>"$TMP/badinc.err" || rc=$?
if [ "$rc" -eq 1 ]; then
    pass "cinclude(unistd.h): build exits 1"
else
    bad "cinclude(unistd.h): build exited $rc, wanted 1"
fi
if grep -q 'E600-slice' "$TMP/badinc.err"; then
    pass "cinclude(unistd.h): stderr names E600-slice"
else
    bad "cinclude(unistd.h): no E600-slice: $(tr '\n' ' ' <"$TMP/badinc.err")"
fi
if [ ! -e "$TMP/badinc/demo" ]; then
    pass "cinclude(unistd.h): no binary"
else
    bad "cinclude(unistd.h): a binary was produced"
fi

exit "$fail"
