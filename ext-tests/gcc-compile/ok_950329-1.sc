// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/950329-1.c
// tags: portable c89
// c-note: g is called with zero and with one argument (C89 implicit
// c-note: declaration), so it is declared variadic-only; h is extern
// c-note: i32-returning. for (i = 1;; i = 0) becomes while with i = 0
// c-note: at the loop bottom (the else break skips it, as in C). The
// c-note: implicit-int return gains a return 0.
extern "C" {
    fn g(...) -> i32;
    fn h() -> i32;
}
fn f() -> i32 {
    var i: i32 = 0;
    i = 1;
    while (true) {
        if (h() != 0) {
            if (i != 0) {
                g();
            }
            g(h());
            g(h());
        } else {
            g();
            break;
        }
        i = 0;
    }
    return 0;
}
