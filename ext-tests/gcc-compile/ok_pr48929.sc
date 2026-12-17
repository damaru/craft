// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr48929.c
// tags: portable c89 gcc-ext
// c-note: dg option -findirect-inlining is dropped (an inlining
// c-note: hint only). Definitions are ordered f4, f3, f2, f1
// c-note: (SafeC has no forward declarations); bar is extern "C".
extern "C" {
    fn bar() -> void;
}
fn f4(di: f64, d: f64, dd: ptr f64) -> void {
    if ((d == 0.0) && (di == 0.0)) {
        unsafe {
            *dd = 0.0;
        }
    }
    bar();
}
fn f3(i: i32, d: f64) -> void {
    var di: f64 = i as f64;
    var dd: f64 = 0.0;
    f4(di, d, (&dd) as ptr f64);
}
fn f2(i: i32, d: f64) -> void {
    if (d < 0.0) {
        f3(i, d);
    }
}
fn f1() -> void {
    f2(0, 1.0);
}
