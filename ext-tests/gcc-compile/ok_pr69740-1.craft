// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr69740-1.c
// tags: portable c89
// c-note: The goto l1 is kept inside unsafe; its target is the empty label
// c-note: at the tail of the else block.
var a: c_char = 0;
var b: c_short = 0;
fn fn1() -> void {
    var bv: c_short = 0;
    unsafe {
        bv = b;
    }
    if (bv == (0 as c_short)) {
    } else {
        var cbuf: [1]i32 = [0];
        l1: ;
    }
    var av: c_char = 0;
    unsafe {
        av = a;
    }
    if (av != (0 as c_char)) {
        unsafe {
            goto l1;
        }
    }
}
