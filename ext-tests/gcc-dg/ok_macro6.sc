// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/macro6.c
// tags: portable needs-cpp
// c-note: dg-do run; hand-expanded: X(X) -> 4+e, X(X(f)) -> 4+4+f, h(e)(h(e)) -> e+e+f.
extern "C" {
    fn abort() -> void;
}
var e: i32 = 10;
var f: i32 = 100;
fn main() -> i32 {
    if (4 + e != 14) {
        abort();
    }
    if (4 + 4 + f != 108) {
        abort();
    }
    if (e + e + f != 120) {
        abort();
    }
    return 0;
}
