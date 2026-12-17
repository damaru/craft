// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/xcsebug.c
// tags: portable c89
// c-note: global reads/writes, the (&g1 + i - 1) pointer arithmetic
// c-note: and both dereference stores are sequenced inside one
// c-note: unsafe block (g2 is kept, unused, as in C).
var g1: i32 = 0;
var g2: i32 = 0;
fn foo() -> void {
    var i: i32 = 1;
    var x: i32 = 0;
    unsafe {
        x = g1;
        var gp: ptr i32 = (&g1) as ptr i32;
        *(gp + ((i - 1) as usize)) = x + 1;
        x = g1;
        *(gp + ((i - 1) as usize)) = x + 1;
        g1 += 1;
    }
}
