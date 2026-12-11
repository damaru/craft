// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/macro3.c
// tags: portable needs-cpp c99
// c-note: dg-do run; hand-expanded macros: c(c)(c) -> d (4), apply(half,200) -> half(200) -> 100.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var d: i32 = 4;
fn main() -> i32 {
    var v: i32 = d;
    if (v != 4) {
        abort();
    }
    if ((200 / 2) != 100) {
        abort();
    }
    exit(0);
    return 0;
}
