// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr86636.c
// tags: portable c89
// c-note: ih is a var parameter (the loop assigns it).
fn n2(var ih: i32) -> void {
    while (ih < 1) {
        ih += 1;
    }
}
