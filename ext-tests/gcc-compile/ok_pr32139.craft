// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr32139.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((const)) on bar is dropped. The
// c-note: (cond ? foo : bar)() function-pointer calls are spelled
// c-note: as if/else branches calling foo/bar directly (twice, as
// c-note: written). The function named test is renamed test_fn
// c-note: (test collides with a prelude name).
extern "C" {
    fn foo() -> i32;
    fn bar() -> i32;
}
fn test_fn(x: i32) -> i32 {
    var a: i32 = 0;
    if (x == 10000) {
        a = foo();
    } else {
        a = bar();
    }
    var b: i32 = 0;
    if (x == 10000) {
        b = foo();
    } else {
        b = bar();
    }
    return a + b;
}
