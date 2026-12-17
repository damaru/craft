// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/fp-cmp-6.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #ifndef __OPTIMIZE__ keeps the link_error definition (it calls abort).
// c-note: The const dnan global becomes a local var (a file-scope float
// c-note: initializer is rejected), and x becomes a local.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn link_error() -> void {
    abort();
}
fn main() -> i32 {
    var dnan: f64 = (1.0 / 0.0) - (1.0 / 0.0);
    var x: f64 = 1.0;
    if (dnan == dnan) {
        link_error();
    }
    if (dnan != x) {
        x = 1.0;
    } else {
        link_error();
    }
    if (dnan < x) {
        link_error();
    }
    if (dnan > x) {
        link_error();
    }
    if (dnan <= x) {
        link_error();
    }
    if (dnan >= x) {
        link_error();
    }
    if (dnan == x) {
        link_error();
    }
    exit(0);
    return 0;
}
