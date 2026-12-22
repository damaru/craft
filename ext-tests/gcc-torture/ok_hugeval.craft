// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/hugeval.c
// tags: portable c89 needs-libc needs-cpp
// c-note: The file-scope const float globals become locals in main (a
// c-note: file-scope float initializer is rejected). HUGE_VAL is resolved to
// c-note: 1.0 / 0.0, the same value as pinf.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var zero: f64 = 0.0;
    var pone: f64 = 1.0;
    var none: f64 = -1.0;
    var pinf: f64 = 1.0 / 0.0;
    var ninf: f64 = (-1.0) / 0.0;
    var huge: f64 = 1.0 / 0.0;
    if (pinf != pone / zero) {
        abort();
    }
    if (ninf != none / zero) {
        abort();
    }
    if (huge != pinf) {
        abort();
    }
    if ((-huge) != ninf) {
        abort();
    }
    exit(0);
    return 0;
}
