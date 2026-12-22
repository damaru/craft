// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000917-1.c
// tags: portable c99 needs-libc
// c-note: compound literals become struct literals. The GCC statement
// c-note: expression *({ ({ one(); &a; }); }) = zero() is rewritten as
// c-note: calling one(), taking p = &a, then assigning *p = zero() in unsafe.
struct int3 {
    a: i32,
    b: i32,
    c: i32,
}
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn one() -> int3 {
    return int3 { a: 1, b: 1, c: 1 };
}
fn zero() -> int3 {
    return int3 { a: 0, b: 0, c: 0 };
}
fn main() -> i32 {
    var a: int3 = int3 { a: 0, b: 0, c: 0 };
    var p: ptr int3 = null;
    unsafe {
        var _u: int3 = one();
        p = (&a) as ptr int3;
        *p = zero();
    }
    if (a.a != 0 && a.b != 0 && a.c != 0) {
        abort();
    }
    exit(0);
    return 0;
}
