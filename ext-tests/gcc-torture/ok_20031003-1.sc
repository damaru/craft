// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20031003-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #if INT_MAX == 2147483647 is true here, so the checks are kept.
// c-note: float-to-int casts go through f32 locals as in C; the -fno-
// c-note: trapping-math option has no SafeC equivalent and is dropped.
extern "C" {
    fn abort() -> void;
}
fn f1() -> i32 {
    var v: f32 = 2147483648.0;
    return v as i32;
}
fn f2() -> i32 {
    var v: f32 = 2147483647 as f32;
    return v as i32;
}
fn main() -> i32 {
    if (f1() != 2147483647) {
        abort();
    }
    if (f2() != 2147483647) {
        abort();
    }
    return 0;
}
