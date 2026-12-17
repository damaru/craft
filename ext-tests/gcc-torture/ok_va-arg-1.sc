// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: va_list/va_start/va_arg have no SafeC equivalent, so f takes
// c-note: the three trailing unsigned long arguments concretely
// c-note: (10, 11, 0 from the sole call in main) and stdarg.h is
// c-note: dropped; typedef unsigned long becomes c_ulong.
type L = c_ulong;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(p0: L, p1: L, p2: L, p3: L, p4: L, p5: L, p6: L, p7: L, p8: L, v0: L, v1: L, v2: L) -> void {
    if (v0 != 10 as L) {
        abort();
    }
    if (v1 != 11 as L) {
        abort();
    }
    if (v2 != 0 as L) {
        abort();
    }
    return;
}
fn main() -> i32 {
    f(1 as L, 2 as L, 3 as L, 4 as L, 5 as L, 6 as L, 7 as L, 8 as L, 9 as L, 10 as L, 11 as L, 0 as L);
    exit(0);
    return 0;
}
