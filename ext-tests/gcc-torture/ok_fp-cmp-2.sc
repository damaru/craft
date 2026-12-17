// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/fp-cmp-2.c
// tags: portable c89 needs-libc needs-cpp
// c-note: signal(SIGFPE, leave) is dropped: signal handlers have no SafeC
// c-note: equivalent, and leave is only used as that handler. The fnan/x globals
// c-note: become f32 locals in main.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var fnan: f32 = ((1.0 / 0.0) as f32) - ((1.0 / 0.0) as f32);
    var x: f32 = 1.0 as f32;
    if (fnan == fnan) {
        abort();
    }
    if (fnan != x) {
        x = 1.0 as f32;
    } else {
        abort();
    }
    if (fnan < x) {
        abort();
    }
    if (fnan > x) {
        abort();
    }
    if (fnan <= x) {
        abort();
    }
    if (fnan >= x) {
        abort();
    }
    if (fnan == x) {
        abort();
    }
    exit(0);
    return 0;
}
