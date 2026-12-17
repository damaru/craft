// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030109-1.c
// tags: portable c99 needs-libc
// c-note: flexible array member z is dropped (never used; no SafeC flexible
// c-note: array); designated initializer becomes field literal; x is const
// c-note: because it is never assigned.
struct X {
    a: i32,
    b: i32,
}
const x: X = X { b: 40 };
extern "C" {
    fn abort() diverges;
}
fn main() -> i32 {
    if (x.b != 40) {
        abort();
    }
    return 0;
}
