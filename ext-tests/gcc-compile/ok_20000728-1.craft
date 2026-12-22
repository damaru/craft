// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000728-1.c
// tags: portable c89
// c-note: for(;;) becomes while (true). The inner long foo is renamed
// c-note: foo_l (it shadows fn foo); it is zero-initialized (the C value
// c-note: is uninitialized and unobserved).
struct clock {
    sec: c_long,
    usec: c_long
}
fn foo() -> i32 {
    var clock_old: clock = clock { sec: 0, usec: 0 };
    while (true) {
        var foo_l: c_long = 0;
        if (foo_l == clock_old.sec && (0 as c_long) == clock_old.usec) {
        }
    }
    return 0;
}
