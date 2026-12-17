// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr80692.c
// tags: portable c99 needs-libc gcc-ext
// c-note: _Decimal64 has no SafeC spelling; mapped to f64 (as long double
// c-note: is), since only signed-zero equality is observed.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var d: f64 = -0.0;
    if (d != 0.0) {
        abort();
    }
    if (d != -0.0) {
        abort();
    }
    return 0;
}
