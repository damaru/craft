// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/pr84235.c
// tags: portable c99 needs-libc
// c-note: _Bool local is a bool; 1.0 / 0.0 is the C infinity constant.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var d: f64 = 1.0 / 0.0;
    var b: bool = (d == d) && ((d - d) != (d - d));
    if (!b) {
        abort();
    }
    return 0;
}
