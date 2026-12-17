// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/pr36332.c
// tags: portable c89 needs-libc gcc-ext
// c-note: long double maps to f64 and __LDBL_MAX__ to the largest
// c-note: finite f64, 1.7976931348623157e308; __builtin_infl()
// c-note: becomes the canonical infinity bit pattern through a union
// c-note: (as in ok_copysign2.sc), and __builtin_abort becomes abort.
union DB {
    u: u64,
    d: f64
}
extern "C" {
    fn abort() -> void;
}
fn inf_d() -> f64 {
    var b: DB = DB { u: (2047 as u64) << (52 as u64), d: 0.0 };
    unsafe {
        return b.d;
    }
}
fn foo(ld: f64) -> i32 {
    if (ld == inf_d()) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    if (foo(1.7976931348623157e308) != 0) {
        abort();
    }
    return 0;
}
