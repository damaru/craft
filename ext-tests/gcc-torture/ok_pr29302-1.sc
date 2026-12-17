// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/pr29302-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: long double becomes f64. 1/0.0 is written as the
// c-note: overflowing product 1e308 * 10.0, which yields +infinity
// c-note: without a division by zero (SafeC traps on / 0). The
// c-note: __DBL_MIN_EXP__ check is folded away (it is -1021 on
// c-note: IEEE targets, so the early return is not taken).
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var infv: f64 = 1.0e308 * 10.0;
    var x: f64 = infv;
    var n: i32 = 0;
    if (x == infv) {
        n = 1;
    }
    if (n == 1) {
        return 0;
    } else {
        abort();
    }
    return 0;
}
