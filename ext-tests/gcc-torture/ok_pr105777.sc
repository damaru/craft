// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr105777.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the included tree-ssa/pr105777.c fns are inlined here;
// c-note: __builtin_mul_overflow_p is rewritten as the helpers
// c-note: ovf_i32m (i64 product range check) and ovf_longm
// c-note: (division-bound check against the c_long limits built
// c-note: from (2^64 - 1) >> 1). __INT_MAX__/__LONG_MAX__ spell
// c-note: the concrete limits; the || chains in main are
// c-note: sequenced as separate checks (same abort behaviour).
extern "C" {
    fn abort() -> void;
}
fn ovf_i32m(x: i32, m: i32) -> i32 {
    var p: i64 = (x as i64) * (m as i64);
    if (p > 2147483647 || p < (0 - 2147483647) - 1) {
        return 1;
    }
    return 0;
}
fn ovf_longm(x: c_long, m: c_long) -> i32 {
    var maxv: c_long = (((0 as c_ulonglong) - 1) >> 1) as c_long;
    var minv: c_long = (0 as c_long) - maxv - 1;
    if (m > (0 as c_long)) {
        if (x > maxv / m || x < minv / m) {
            return 1;
        }
        return 0;
    }
    if (m < (0 as c_long)) {
        if (x > minv / m || x < maxv / m) {
            return 1;
        }
        return 0;
    }
    return 0;
}
fn foo_fn(x: i32) -> i32 {
    return ovf_i32m(x, 35);
}
fn bar_fn(x: c_long) -> i32 {
    return ovf_longm(x, 35 as c_long);
}
fn baz_fn(x: i32) -> i32 {
    return ovf_i32m(42, x);
}
fn qux_fn(x: c_long) -> i32 {
    return ovf_longm(42 as c_long, x);
}
fn corge_fn(x: i32) -> i32 {
    return ovf_i32m(x, -39);
}
fn garply_fn(x: c_long) -> i32 {
    return ovf_longm(x, -39 as c_long);
}
fn grault_fn(x: i32) -> i32 {
    return ovf_i32m(-46, x);
}
fn waldo_fn(x: c_long) -> i32 {
    return ovf_longm(-46 as c_long, x);
}
fn main() -> i32 {
    var lmax: c_long = (((0 as c_ulonglong) - 1) >> 1) as c_long;
    var lmin: c_long = (0 as c_long) - lmax - 1;
    if (foo_fn(0) != 0) {
        abort();
    }
    if (foo_fn(2147483647 / 35) != 0) {
        abort();
    }
    if (foo_fn(2147483647 / 35 + 1) != 1) {
        abort();
    }
    if (foo_fn(2147483647) != 1) {
        abort();
    }
    if (foo_fn((0 - 2147483647 - 1) / 35) != 0) {
        abort();
    }
    if (foo_fn((0 - 2147483647 - 1) / 35 - 1) != 1) {
        abort();
    }
    if (foo_fn((0 - 2147483647 - 1)) != 1) {
        abort();
    }
    if (bar_fn(0) != 0) {
        abort();
    }
    if (bar_fn(lmax / 35) != 0) {
        abort();
    }
    if (bar_fn(lmax / 35 + 1) != 1) {
        abort();
    }
    if (bar_fn(lmax) != 1) {
        abort();
    }
    if (bar_fn(lmin / 35) != 0) {
        abort();
    }
    if (bar_fn(lmin / 35 - 1) != 1) {
        abort();
    }
    if (bar_fn(lmin) != 1) {
        abort();
    }
    if (baz_fn(0) != 0) {
        abort();
    }
    if (baz_fn(2147483647 / 42) != 0) {
        abort();
    }
    if (baz_fn(2147483647 / 42 + 1) != 1) {
        abort();
    }
    if (baz_fn(2147483647) != 1) {
        abort();
    }
    if (baz_fn((0 - 2147483647 - 1) / 42) != 0) {
        abort();
    }
    if (baz_fn((0 - 2147483647 - 1) / 42 - 1) != 1) {
        abort();
    }
    if (baz_fn((0 - 2147483647 - 1)) != 1) {
        abort();
    }
    if (qux_fn(0) != 0) {
        abort();
    }
    if (qux_fn(lmax / 42) != 0) {
        abort();
    }
    if (qux_fn(lmax / 42 + 1) != 1) {
        abort();
    }
    if (qux_fn(lmax) != 1) {
        abort();
    }
    if (qux_fn(lmin / 42) != 0) {
        abort();
    }
    if (qux_fn(lmin / 42 - 1) != 1) {
        abort();
    }
    if (qux_fn(lmin) != 1) {
        abort();
    }
    if (corge_fn(0) != 0) {
        abort();
    }
    if (corge_fn(2147483647 / -39) != 0) {
        abort();
    }
    if (corge_fn(2147483647 / -39 + 1) != 1) {
        abort();
    }
    if (corge_fn(2147483647) != 1) {
        abort();
    }
    if (corge_fn((0 - 2147483647 - 1) / -39) != 0) {
        abort();
    }
    if (corge_fn((0 - 2147483647 - 1) / -39 - 1) != 1) {
        abort();
    }
    if (corge_fn((0 - 2147483647 - 1)) != 1) {
        abort();
    }
    if (garply_fn(0) != 0) {
        abort();
    }
    if (garply_fn(lmax / -39) != 0) {
        abort();
    }
    if (garply_fn(lmax / -39 + 1) != 1) {
        abort();
    }
    if (garply_fn(lmax) != 1) {
        abort();
    }
    if (garply_fn(lmin / -39) != 0) {
        abort();
    }
    if (garply_fn(lmin / -39 - 1) != 1) {
        abort();
    }
    if (garply_fn(lmin) != 1) {
        abort();
    }
    if (grault_fn(0) != 0) {
        abort();
    }
    if (grault_fn(2147483647 / -46) != 0) {
        abort();
    }
    if (grault_fn(2147483647 / -46 + 1) != 1) {
        abort();
    }
    if (grault_fn(2147483647) != 1) {
        abort();
    }
    if (grault_fn((0 - 2147483647 - 1) / -46) != 0) {
        abort();
    }
    if (grault_fn((0 - 2147483647 - 1) / -46 - 1) != 1) {
        abort();
    }
    if (grault_fn((0 - 2147483647 - 1)) != 1) {
        abort();
    }
    if (waldo_fn(0) != 0) {
        abort();
    }
    if (waldo_fn(lmax / -46) != 0) {
        abort();
    }
    if (waldo_fn(lmax / -46 + 1) != 1) {
        abort();
    }
    if (waldo_fn(lmax) != 1) {
        abort();
    }
    if (waldo_fn(lmin / -46) != 0) {
        abort();
    }
    if (waldo_fn(lmin / -46 - 1) != 1) {
        abort();
    }
    if (waldo_fn(lmin) != 1) {
        abort();
    }
    return 0;
}
