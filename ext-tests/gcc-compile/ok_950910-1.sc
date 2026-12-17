// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/950910-1.c
// tags: portable c89
// c-note: K&R definition normalised (p is a var ptr c_char because
// c-note: the body steps it). *++p and *p reads and p++ steps are
// c-note: sequenced inside unsafe. g is an implicit declaration
// c-note: normalised to extern (c_char argument, i32 return).
extern "C" {
    fn g(ch: c_char) -> i32;
}
fn f(var p: ptr c_char) -> i32 {
    var c: c_char = 0;
    unsafe {
        p = p + 1;
        c = *p;
    }
    if (c != (' ' as c_char)) {
        return 0;
    }
    while (true) {
        unsafe {
            c = *p;
        }
        if (g(c) != 0) {
            unsafe {
                p = p + 1;
            }
        } else {
            if (c == (' ' as c_char)) {
                break;
            }
            return 0;
        }
    }
    return 1;
}
