// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921202-2.c
// tags: portable c89
// c-note: the unspecified parameters are implicit int; x is a var
// c-note: parameter because the body increments it. f (implicit
// c-note: int) gets a fall-off return 0.
fn f(var x: i32, c: i32) -> i32 {
    while (true) {
        if ((x << c) != 0) {
            break;
        }
        x += 1;
    }
    return 0;
}
