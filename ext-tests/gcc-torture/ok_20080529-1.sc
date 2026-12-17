// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20080529-1.c
// tags: portable c99 needs-libc
// c-note: fn test renamed test_fn (test is a reserved name). !!c * 7LL == 0
// c-note: rewritten as c == 0.0 (multiplying by nonzero 7 changes nothing).
extern "C" {
    fn abort() -> void;
}
fn test_fn(c: f32) -> i32 {
    if (c == 0.0) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    if (test_fn(1.0) != 0) {
        abort();
    }
    return 0;
}
