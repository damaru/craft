// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/fp-cmp-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: signal(SIGFPE, leave) is dropped: signal handlers have no SafeC
// c-note: equivalent, and leave is only used as that handler. The dnan/x globals
// c-note: become locals in main.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var dnan: f64 = (1.0 / 0.0) - (1.0 / 0.0);
    var x: f64 = 1.0;
    if (dnan == dnan) {
        abort();
    }
    if (dnan != x) {
        x = 1.0;
    } else {
        abort();
    }
    if (dnan < x) {
        abort();
    }
    if (dnan > x) {
        abort();
    }
    if (dnan <= x) {
        abort();
    }
    if (dnan >= x) {
        abort();
    }
    if (dnan == x) {
        abort();
    }
    exit(0);
    return 0;
}
