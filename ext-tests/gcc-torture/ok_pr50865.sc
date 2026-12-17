// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr50865.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: INT64_MIN is written as (1 as c_longlong) << 63, which
// c-note: wraps to INT64_MIN; the decimal literal is rejected (E313).
// c-note: volatile qualifiers are dropped (no SafeC volatile spelling);
// c-note: __builtin_abort becomes abort from an extern "C" block.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var l1: c_longlong = 1 as c_longlong;
    var l2: c_longlong = -1 as c_longlong;
    var l3: c_longlong = -1 as c_longlong;
    var imin: c_longlong = (1 as c_longlong) << (63 as c_longlong);
    if ((imin % (1 as c_longlong)) != (0 as c_longlong)) {
        abort();
    }
    if ((imin % l1) != (0 as c_longlong)) {
        abort();
    }
    if (l2 == (-1 as c_longlong)) {
        if ((imin % (1 as c_longlong)) != (0 as c_longlong)) {
            abort();
        }
    } else if ((imin % (-l2)) != (0 as c_longlong)) {
        abort();
    }
    if ((imin % (-l3)) != (0 as c_longlong)) {
        abort();
    }
    return 0;
}
