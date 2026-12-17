// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr58343.c
// tags: portable c89
// c-note: the lbl: goto self-loop is rewritten as a while loop
// c-note: that re-tests b && a (the loop runs exactly when the C
// c-note: goto would jump back). The global a is read and written
// c-note: inside unsafe; the empty for body is a decrement loop.
var a: i32 = 0;
fn main() -> i32 {
    var b: i32 = 0;
    unsafe {
        b = a;
        a = 1;
    }
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    while (av > 0) {
        unsafe {
            a -= 1;
            av = a;
        }
    }
    while (true) {
        var av2: i32 = 0;
        unsafe {
            av2 = a;
        }
        if (!((b != 0) && (av2 != 0))) {
            break;
        }
    }
    return 0;
}
