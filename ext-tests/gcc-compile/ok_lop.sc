// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/lop.c
// tags: portable c89
// c-note: the do-while becomes while (true) with a break when a < -1; the
// c-note: implicit-int return becomes void.
fn lop(var a: i32) -> void {
    while (true) {
        a -= 1;
        if (a < -1) {
            break;
        }
    }
}
