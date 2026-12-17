// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr12517.c
// tags: portable c89
// c-note: The f/g prototypes become extern "C" fns; int conditions get
// c-note: != 0 tests, the g(...) ternaries are sequenced, and
// c-note: do { ... } while (--c) becomes step-then-test in a loop.
// c-note: Parameter c is var because the loop decrements it.
extern "C" {
    fn f() -> i32;
    fn g(x: i32) -> void;
}
fn h(a: i32, b: i32, var c: i32) -> void {
    var i: i32 = f();
    if ((b != 0) && ((i & 4) != 0)) {
        if ((i & 8) != 0) {
            g(0);
        } else {
            g(1);
        }
    }
    if (a != 0) {
        while (true) {
            if ((i & 8) != 0) {
                g(0);
            }
            if ((i & 4) != 0) {
                if (i != 0) {
                    g(0);
                } else {
                    g(1);
                }
            }
            c -= 1;
            if (c == 0) {
                break;
            }
        }
    }
}
