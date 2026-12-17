// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39999.c
// tags: portable c89
// c-note: foo is declared in an extern block; A1/A2 are var
// c-note: parameters because the swap assigns to them. The do-while
// c-note: is a while(true) with a break on the A2[-1] test read
// c-note: inside unsafe. foo(A1-1) pointer casts are inside unsafe.
extern "C" {
    fn foo(p: ptr void) -> void;
}
fn MMAPGCD(var A1: ptr i32, var A2: ptr i32) -> void {
    var t: ptr i32 = null;
    while (true) {
        t = A1;
        A1 = A2;
        A2 = t;
        var cond: i32 = 0;
        unsafe {
            cond = A2[((0 as usize) - 1)];
        }
        if (cond == 0) {
            break;
        }
    }
    var p1: ptr void = null;
    var p2: ptr void = null;
    unsafe {
        p1 = (A1 - 1) as ptr void;
        p2 = (A2 - 1) as ptr void;
    }
    foo(p1);
    foo(p2);
}
