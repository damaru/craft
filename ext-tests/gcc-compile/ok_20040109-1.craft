// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040109-1.c
// tags: portable c89
// c-note: switch fall-through (default falls into cases 2 and 1, all
// c-note: assigning a = 0) collapsed into one default arm; case 0
// c-note: remains a no-op arm.
fn foo(a: c_uint, b: c_uint) -> void {
    var a1: c_uint = a;
    if (a1 > b) {
        while (a1 != 0) {
            match (b) {
                0 => {
                }
                default => {
                    a1 = 0;
                }
            }
        }
    }
}
