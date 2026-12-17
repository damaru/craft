// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/mtst.c
// tags: portable c89
// c-note: the goto foo1/foo2 exits are rewritten as returns; c is
// c-note: a var parameter because the body assigns it. The three
// c-note: p[i] reads are sequenced inside unsafe.
fn foo(p: ptr i32, var c: i32) -> i32 {
    var a: i32 = 0;
    var b: i32 = 0;
    unsafe {
        a = p[0 as usize];
        b = p[1 as usize];
        c = p[2 as usize];
    }
    if (b == 0) {
        return 1;
    }
    if (b < 0) {
        return 2;
    }
    return a + b + c;
}
