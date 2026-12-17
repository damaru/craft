// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920702-1.c
// tags: portable c89
// c-note: K&R empty parameter list normalised. register is dropped.
// c-note: The negative shift count is UB in C; it is kept as written
// c-note: for this compile-only test. The var global write is in unsafe.
var somevar: i32 = 0;
fn yylex() -> void {
    var result: i32 = 0;
    var num_bits: i32 = -1;
    if (((result >> -1) & 1) != 0) {
        unsafe {
            somevar = 99;
        }
    }
}
