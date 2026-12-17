// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/unsafe-fp-assoc.c
// tags: portable c89 needs-libc needs-cpp
// c-note: DBL_MAX from float.h (not in the cinclude set) is the literal
// c-note: 1.7976931348623157e308; the file-scope const double becomes a
// c-note: local var in foo (item-level float consts are rejected).
extern "C" {
    fn abort() -> void;
}
fn foo(x: f64) -> f64 {
    var cc: f64 = 1.7976931348623157e308;
    return (((x * cc) * cc) * cc);
}
fn main() -> i32 {
    var d: f64 = foo(0.0);
    if (d != 0.0) {
        abort();
    }
    return 0;
}
